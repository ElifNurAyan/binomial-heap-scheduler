#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>
typedef struct process_node{
   char p_id[5];
   int total_time;
   int arrive_time;
   int rest_time;
   int total_waiting_time;
   int how_many_enters;
   int isDone;
   int arrived;
   int last_entered_time;
} Process;

typedef struct BHNode {
    Process* p;
    double priority;
    int degree;
    struct BHNode *child;
    struct BHNode *parent;
    struct BHNode *sibling;
} BHNode;

typedef struct BinomialHeap {
    BHNode *head;
} BinomialHeap;

BHNode *nodeInit(Process *process, double priority){
    BHNode *node = (BHNode *)malloc(sizeof(BHNode));
    if (node == NULL)
        return NULL;

    node->p = process;
    node->priority = priority;
    node->degree = 0;
    node->child = NULL;
    node->parent = NULL;
    node->sibling = NULL;

    return node;
}

BinomialHeap *heapInit(void){
    BinomialHeap *heap;

    heap = (BinomialHeap *)malloc(sizeof(BinomialHeap));
    if (heap == NULL)
        return NULL;

    heap->head = NULL;
    return heap;
}

BHNode *heapMerge(BinomialHeap *heap1, BinomialHeap *heap2){
    BHNode *head;
    BHNode *tail;
    BHNode *h1It;
    BHNode *h2It;

    if (heap1->head == NULL)
        return heap2->head;
    if (heap2->head == NULL)
        return heap1->head;

    h1It = heap1->head;
    h2It = heap2->head;

    if (h1It->degree <= h2It->degree) {
        head = h1It;
        h1It = h1It->sibling;
    } else {
        head = h2It;
        h2It = h2It->sibling;
    }

    tail = head;

    while (h1It != NULL && h2It != NULL) {
        if (h1It->degree <= h2It->degree) {
            tail->sibling = h1It;
            h1It = h1It->sibling;
        } else {
            tail->sibling = h2It;
            h2It = h2It->sibling;
        }
        tail = tail->sibling;
    }

    tail->sibling = (h1It != NULL) ? h1It : h2It;
    return head;
}

BHNode *heapUnion(BinomialHeap *original, BinomialHeap *uni){
    BHNode *new_head;
    BHNode *prev;
    BHNode *aux;
    BHNode *next;

    new_head = heapMerge(original, uni);
    original->head = NULL;
    uni->head = NULL;

    if (new_head == NULL)
        return NULL;

    prev = NULL;
    aux = new_head;
    next = aux->sibling;

    while (next != NULL) {
        if (aux->degree != next->degree ||
            (next->sibling != NULL &&
             next->sibling->degree == aux->degree)) {

            prev = aux;
            aux = next;

        } else {
            if (aux->priority < next->priority ||
               (aux->priority == next->priority &&
                aux->p->arrive_time <= next->p->arrive_time)) {

                aux->sibling = next->sibling;
                next->parent = aux;
                next->sibling = aux->child;
                aux->child = next;
                aux->degree++;

            } else {
                if (prev == NULL)
                    new_head = next;
                else
                    prev->sibling = next;

                aux->parent = next;
                aux->sibling = next->child;
                next->child = aux;
                next->degree++;
                aux = next;
            }
        }
        next = aux->sibling;
    }

    return new_head;
}

void heapInsert(BinomialHeap *heap, Process *process, double priority){
    BinomialHeap *temp;
    BHNode *node;

    node = nodeInit(process, priority);
    if (node == NULL)
        return;

    temp = heapInit();
    if (temp == NULL) {
        free(node);
        return;
    }

    temp->head = node;
    heap->head = heapUnion(heap, temp);
    free(temp);
}

void heapRemove(BinomialHeap *heap, BHNode *node, BHNode *before){
    BinomialHeap *temp;
    BHNode *child;
    BHNode *new_head;
    BHNode *next;

    if (node == heap->head)
        heap->head = node->sibling;
    else if (before != NULL)
        before->sibling = node->sibling;

    new_head = NULL;
    child = node->child;

    while (child != NULL) {
        next = child->sibling;
        child->sibling = new_head;
        child->parent = NULL;
        new_head = child;
        child = next;
    }

    temp = heapInit();
    if (temp == NULL)
        return;

    temp->head = new_head;
    heap->head = heapUnion(heap, temp);
    free(temp);
}

BHNode *heapMin(BinomialHeap *heap){
    BHNode *min;
    BHNode *min_prev;
    BHNode *curr;
    BHNode *prev;

    if (heap->head == NULL)
        return NULL;

    min = heap->head;
    min_prev = NULL;
    prev = min;
    curr = min->sibling;

    while (curr != NULL) {
        if (curr->priority < min->priority ||
            (curr->priority == min->priority &&
             curr->p->arrive_time < min->p->arrive_time)) {
            min = curr;
            min_prev = prev;
        }
        prev = curr;
        curr = curr->sibling;
    }

    heapRemove(heap, min, min_prev);
    return min;
}

void heapFree(BinomialHeap *heap){
    while (heapMin(heap) != NULL)
        ;
    free(heap);
}

double first_time_priority(Process *p){
    return p->total_time;
}

double otherwise(Process *p, int e_max){
    double ei = (double)p->total_time;
    double e_new = (double)p->rest_time;
    double c = 1.0 / exp(-pow((2.0 * ei) / (3.0 * e_max), 3.0));
    return c * e_new;
}

void reset(Process *process){
    process->rest_time = process->total_time;
    process->how_many_enters = 0;
    process->isDone = 0;
    process->arrived = 0;
    process->total_waiting_time = 0;
    process->last_entered_time = 0;
}

void waiting_timer(Process *p, int time){
    p->total_waiting_time += time - p->last_entered_time;
}

void awts(double *awt_array, int ind, Process *process_array, int number_of_p){
    double wait = 0;

    for (int i = 0; i < number_of_p; i++) {
        wait += process_array[i].total_waiting_time;
    }

    awt_array[ind] = wait / number_of_p;
}

int min_int(int resttime, int q){
    if (q < resttime)
        return q;
    else if (resttime < q){
        return resttime;
    }
    else
        return q;
}

void cpu_print(int q, int max, int number_of_p, Process *process_array)
{
    BinomialHeap *bh = heapInit();
    int time = 0;
    BHNode *cpu = NULL;
    int doneProcess = 0;

    for (int i = 0; i < number_of_p; i++) {
        reset(&process_array[i]);
    }

    while (doneProcess != number_of_p) {
        for (int i = 0; i < number_of_p; i++) {
            if (process_array[i].arrived == 0 && process_array[i].arrive_time == time) {
                process_array[i].arrived = 1;
                process_array[i].last_entered_time = time;

                heapInsert(bh, &process_array[i], first_time_priority(&process_array[i]));
            }
        }

        if (cpu == NULL) {
            if (bh->head != NULL) {
                cpu = heapMin(bh);
                waiting_timer(cpu->p, time);
            } else {
                int min= 0;
                int found = 0;
                for (int i = 0; i < number_of_p; i++) {
                    if (process_array[i].arrived == 0) {
                        if (!found) {
                            min = process_array[i].arrive_time;
                            found = 1;
                        } else if (process_array[i].arrive_time < min) {
                            min = process_array[i].arrive_time;
                        }
                    }
                }

                if (found) {
                    time = min;
                    continue;
                } else {
                    break;
                }
            }
        }

        int ttime = min_int(cpu->p->rest_time, q);
        for (int i = 0; i < number_of_p; i++) {
            if (process_array[i].arrived == 0) {
                int at = process_array[i].arrive_time;
                if (at > time && at <= time + ttime) {
                    process_array[i].arrived = 1;
                    process_array[i].last_entered_time = at;

                    heapInsert(bh, &process_array[i], first_time_priority(&process_array[i]));
                }
            }
        }

        int time_old = time;
        time += ttime;
        cpu->p->rest_time -= ttime;

        for (int t = time_old; t < time; t++) {
            printf("Time %d-%d: CPU -> %s\n", t, t+1, cpu->p->p_id);
        }

        if (cpu->p->rest_time == 0) {
            cpu->p->isDone = 1;
            doneProcess++;

            free(cpu);
            cpu = NULL;
        } else {
            cpu->p->how_many_enters++;
            cpu->p->last_entered_time = time;

            heapInsert(bh, cpu->p, otherwise(cpu->p, max));

            free(cpu);
            cpu = NULL;
        }
    }
    printf("--------------------------------------------------\n");
    for (int i = 0; i < number_of_p; i++) {
        printf("PID: %s Waiting Time: %d\n",process_array[i].p_id,process_array[i].total_waiting_time);
    }
    heapFree(bh);
}

int main(int argc, char* argv[]){
    FILE *fptr = fopen(argv[1], "r");
    if (fptr == NULL) {
        printf("Error");
        return 1;
    }

    char line[20];
    int number_of_p=0;
    while(fgets(line,20,fptr)!=NULL){
        number_of_p++;
    }
    fclose(fptr);

    Process* process_array=malloc(sizeof(Process)*number_of_p);

    fptr = fopen(argv[1], "r");
    if (fptr == NULL) {
        printf("Error");
        return 1;
    }

    int index=0;
    while (index < number_of_p && fgets(line,20, fptr) != NULL){
        char p_id_s[5];
        int total_time;
        int arrive_time;

        sscanf(line, "%4s %d %d", p_id_s, &total_time, &arrive_time);
        strcpy(process_array[index].p_id, p_id_s);
        process_array[index].total_time = total_time;
        process_array[index].arrive_time = arrive_time;
        process_array[index].rest_time = total_time;
        process_array[index].total_waiting_time = 0;
        process_array[index].how_many_enters = 0;
        process_array[index].isDone = 0;
        process_array[index].arrived = 0;
        process_array[index].last_entered_time = 0;

        index++;
    }
    fclose(fptr);

    int max=process_array[0].total_time;
    for (int i=1; i<number_of_p; i++){
        if(max<process_array[i].total_time){
            max=process_array[i].total_time;
        }
    }

    double *awt_array = (double *)malloc(sizeof(double) * max);
    int ind = 0;

    for (int q = 1; q <= max; q++) {
        BinomialHeap *bh = heapInit();
        int time = 0;
        BHNode *cpu = NULL;
        int doneProcess = 0;

        
        for (int i = 0; i < number_of_p; i++) {
            reset(&process_array[i]);
        }

        while (doneProcess != number_of_p) {
            for (int i = 0; i < number_of_p; i++) {
                if (process_array[i].arrived == 0 && process_array[i].arrive_time == time) {

                    process_array[i].arrived = 1;
                    process_array[i].last_entered_time = time;

                    heapInsert(bh, &process_array[i], first_time_priority(&process_array[i]));
                }
            }

            if (cpu == NULL) {
                if (bh->head != NULL) {
                    cpu = heapMin(bh); 
                    waiting_timer(cpu->p, time);

                } 
                else {
                    int min;
                    int found = 0;

                    for (int i = 0; i < number_of_p; i++) {
                        if (process_array[i].arrived == 0) {
                            if (!found) {
                                min = process_array[i].arrive_time;
                                found = 1;
                            } else if (process_array[i].arrive_time < min) {
                                min = process_array[i].arrive_time;
                            }
                        }
                    }  
                    time = min;
                    continue;
                }
            }

        int ttime = min_int(cpu->p->rest_time, q);

        for (int i = 0; i < number_of_p; i++) {
            if (process_array[i].arrived == 0) {
                int at = process_array[i].arrive_time;
                if (at > time && at <= time + ttime) {

                    process_array[i].arrived = 1;
                    process_array[i].last_entered_time = at;

                    heapInsert(bh, &process_array[i], first_time_priority(&process_array[i]));
                }
            }
        }

        time += ttime;
        cpu->p->rest_time -= ttime;

        if (cpu->p->rest_time == 0) {
            cpu->p->isDone = 1;
            doneProcess++;

            free(cpu); 
            cpu = NULL;

        } 
        else{
            cpu->p->how_many_enters++;
            cpu->p->last_entered_time = time;

            heapInsert(bh, cpu->p,otherwise(cpu->p, max));

            free(cpu);
            cpu = NULL;
        }
    }

    awts(awt_array, ind, process_array, number_of_p);
    ind++;

    heapFree(bh);
    }

    double awt = awt_array[0];
    int optimizeq = 1;
    for (int i = 1; i < max; i++) {
        if (awt_array[i] < awt) {
            awt = awt_array[i];
            optimizeq = i + 1;
        }
    }

    printf("AWT:%f Q:%d\n", awt, optimizeq);
    cpu_print(optimizeq, max, number_of_p, process_array);

}
