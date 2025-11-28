#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <string.h>
#include "list.h"
#include "util.h"

void TOUPPER(char *arr) {
    for (int i = 0; i < strlen(arr); i++) {
        arr[i] = toupper(arr[i]);
    }
}

void get_input(char *args[], int input[][2], int *n, int *size, int *policy) {
    FILE *input_file = fopen(args[1], "r");
    if (!input_file) {
        fprintf(stderr, "Error: Invalid filepath\n");
        fflush(stdout);
        exit(0);
    }

    parse_file(input_file, input, n, size);
    fclose(input_file);

    TOUPPER(args[2]);

    if ((strcmp(args[2], "-F") == 0) || (strcmp(args[2], "-FIFO") == 0))
        *policy = 1;
    else if ((strcmp(args[2], "-B") == 0) || (strcmp(args[2], "-BESTFIT") == 0))
        *policy = 2;
    else if ((strcmp(args[2], "-W") == 0) || (strcmp(args[2], "-WORSTFIT") == 0))
        *policy = 3;
    else {
        printf("usage: ./mmu <input file> -{F | B | W }\n(F=FIFO | B=BESTFIT | W=WORSTFIT)\n");
        exit(1);
    }
}

/**
 * ALLOCATE MEMORY
 */
void allocate_memory(list_t *freelist, list_t *alloclist, int pid, int blocksize, int policy) {
    node_t *curr = freelist->head;
    node_t *prev = NULL;

    // 1. Find a block big enough
    while (curr != NULL) {
        int curr_size = curr->blk->end - curr->blk->start + 1;
        if (curr_size >= blocksize)
            break;
        prev = curr;
        curr = curr->next;
    }

    // 2. If no space available
    if (curr == NULL) {
        printf("Error: Not Enough Memory\n");
        return;
    }

    // 3. Remove block from free list
    block_t *chosen_block = curr->blk;
    if (prev == NULL)
        freelist->head = curr->next;
    else
        prev->next = curr->next;

    free(curr); // remove node wrapper

    int original_end = chosen_block->end;

    // 4. Allocate memory to PID
    chosen_block->pid = pid;
    chosen_block->end = chosen_block->start + blocksize - 1;

    // 5. Add to allocated list (sorted by address)
    list_add_ascending_by_address(alloclist, chosen_block);

    // 6. Handle leftover fragment
    if (chosen_block->end < original_end) {
        block_t *fragment = malloc(sizeof(block_t));
        fragment->pid = 0;
        fragment->start = chosen_block->end + 1;
        fragment->end = original_end;

        if (policy == 1)
            list_add_to_back(freelist, fragment);
        else if (policy == 2)
            list_add_ascending_by_blocksize(freelist, fragment);
        else if (policy == 3)
            list_add_descending_by_blocksize(freelist, fragment);
    }
}

/**
 * DEALLOCATE MEMORY
 */
void deallocate_memory(list_t *alloclist, list_t *freelist, int pid, int policy) {
    node_t *curr = alloclist->head;
    node_t *prev = NULL;

    // 1. Find matching PID
    while (curr != NULL && curr->blk->pid != pid) {
        prev = curr;
        curr = curr->next;
    }

    // 2. If not found
    if (curr == NULL) {
        printf("Error: Can't locate Memory Used by PID: %d\n", pid);
        return;
    }

    // 3. Remove from alloc list
    block_t *freed_block = curr->blk;
    if (prev == NULL)
        alloclist->head = curr->next;
    else
        prev->next = curr->next;

    free(curr); // remove node, keep block

    // 4. Reset PID
    freed_block->pid = 0;

    // 5. Add back to free list based on policy
    if (policy == 1)
        list_add_to_back(freelist, freed_block);
    else if (policy == 2)
        list_add_ascending_by_blocksize(freelist, freed_block);
    else if (policy == 3)
        list_add_descending_by_blocksize(freelist, freed_block);
}

/**
 * COALESCE (MERGE ADJACENT FREE BLOCKS)
 */
list_t* coalese_memory(list_t *list) {
    list_t *temp_list = list_alloc();
    block_t *blk;

    // Sort by address first
    while ((blk = list_remove_from_front(list)) != NULL) {
        list_add_ascending_by_address(temp_list, blk);
    }

    // Merge adjacent blocks
    list_coalese_nodes(temp_list);

    return temp_list;
}

/**
 * PRINTING UTILITIES (FOR DEBUGGING)
 */
void print_list(list_t *list, char *message) {
    node_t *current = list->head;
    block_t *blk;
    int i = 0;

    printf("%s:\n", message);

    while (current != NULL) {
        blk = current->blk;
        printf("Block %d:\t START: %d\t END: %d", i, blk->start, blk->end);

        if (blk->pid != 0)
            printf("\t PID: %d\n", blk->pid);
        else
            printf("\n");

        current = current->next;
        i++;
    }
}

/* DO NOT MODIFY */
int main(int argc, char *argv[]) {
    int PARTITION_SIZE, inputdata[200][2], N = 0, Memory_Mgt_Policy;
    list_t *FREE_LIST = list_alloc();
    list_t *ALLOC_LIST = list_alloc();
    int i;

    if (argc != 3) {
        printf("usage: ./mmu <input file> -{F | B | W }\n(F=FIFO | B=BESTFIT | W=WORSTFIT)\n");
        exit(1);
    }

    get_input(argv, inputdata, &N, &PARTITION_SIZE, &Memory_Mgt_Policy);

    // Create initial memory partition
    block_t *partition = malloc(sizeof(block_t));
    partition->start = 0;
    partition->end = PARTITION_SIZE - 1;
    partition->pid = 0;
    list_add_to_front(FREE_LIST, partition);

    for (i = 0; i < N; i++) {
        printf("************************\n");
        if (inputdata[i][0] != -99999 && inputdata[i][0] > 0) {
            printf("ALLOCATE: %d FROM PID: %d\n", inputdata[i][1], inputdata[i][0]);
            allocate_memory(FREE_LIST, ALLOC_LIST, inputdata[i][0], inputdata[i][1], Memory_Mgt_Policy);
        } else if (inputdata[i][0] != -99999 && inputdata[i][0] < 0) {
            printf("DEALLOCATE MEM: PID %d\n", abs(inputdata[i][0]));
            deallocate_memory(ALLOC_LIST, FREE_LIST, abs(inputdata[i][0]), Memory_Mgt_Policy);
        } else {
            printf("COALESCE/COMPACT\n");
            FREE_LIST = coalese_memory(FREE_LIST);
        }

        printf("************************\n");
        print_list(FREE_LIST, "Free Memory");
        print_list(ALLOC_LIST, "\nAllocated Memory");
        printf("\n\n");
    }

    list_free(FREE_LIST);
    list_free(ALLOC_LIST);
    return 0;
}
