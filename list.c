// list/list.c
// Implementation for linked list.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "list.h"

list_t *list_alloc() { 
  list_t* list = (list_t*)malloc(sizeof(list_t));
  list->head = NULL;
  return list; 
}

node_t *node_alloc(block_t *blk) {   
  node_t* node = malloc(sizeof(node_t));
  node->next = NULL;
  node->blk = blk;
  return node; 
}

void list_free(list_t *l){
  node_t *current = l->head;
  node_t *temp;
  while (current != NULL) {
    temp = current;
    current = current->next;
    free(temp->blk);
    free(temp);
  }
  free(l);
}

void node_free(node_t *node){
  if (node) {
    free(node->blk);
    free(node);
  }
}

void list_print(list_t *l) {
  node_t *current = l->head;
  block_t *b;
  
  if (current == NULL){
    printf("list is empty\n");
    return;
  }

  while (current != NULL){
    b = current->blk;
    printf("PID=%d START:%d END:%d\n", b->pid, b->start, b->end);
    current = current->next;
  }
}

int list_length(list_t *l) { 
  node_t *current = l->head;
  int i = 0;
  while (current != NULL){
    i++;
    current = current->next;
  }
  return i; 
}

void list_add_to_back(list_t *l, block_t *blk){  
  node_t* newNode = node_alloc(blk);
  newNode->next = NULL;
  if(l->head == NULL){
    l->head = newNode;
  } else {
    node_t *current = l->head;
    while(current->next != NULL){
      current = current->next;
    }
    current->next = newNode;
  }
}

void list_add_to_front(list_t *l, block_t *blk){  
  node_t* newNode = node_alloc(blk);
  newNode->next = l->head;
  l->head = newNode;
}

void list_add_at_index(list_t *l, block_t *blk, int index){
  int i = 0;
  node_t *newNode = node_alloc(blk);
  node_t *current = l->head;

  if(index == 0 || l->head == NULL){
    newNode->next = l->head;
    l->head = newNode;
    return;
  }

  while(i < index - 1 && current->next != NULL){
    current = current->next;
    i++;
  }
  newNode->next = current->next;
  current->next = newNode;
}

/* ✅ Insert by START address (ascending order) */
void list_add_ascending_by_address(list_t *l, block_t *newblk) {
  node_t *newNode = node_alloc(newblk);
  node_t *current = l->head;
  node_t *prev = NULL;

  if (l->head == NULL) {
    l->head = newNode;
    return;
  }

  if (newblk->start < current->blk->start) {
    newNode->next = l->head;
    l->head = newNode;
    return;
  }

  while (current != NULL && newblk->start > current->blk->start) {
    prev = current;
    current = current->next;
  }

  newNode->next = current;
  prev->next = newNode;
}

/* ✅ Insert by block size (ascending order) for BEST FIT */
void list_add_ascending_by_blocksize(list_t *l, block_t *newblk){
  node_t *newNode = node_alloc(newblk);
  node_t *current = l->head;
  node_t *prev = NULL;
  int newSize = newblk->end - newblk->start + 1;

  if (l->head == NULL) {
    l->head = newNode;
    return;
  }

  int currSize = current->blk->end - current->blk->start + 1;
  if (newSize < currSize) {
    newNode->next = l->head;
    l->head = newNode;
    return;
  }

  while (current != NULL && newSize >= (current->blk->end - current->blk->start + 1)) {
    prev = current;
    current = current->next;
  }

  newNode->next = current;
  prev->next = newNode;
}

/* ✅ Insert by block size (descending order) for WORST FIT */
void list_add_descending_by_blocksize(list_t *l, block_t *blk){
  node_t *current;
  node_t *prev;
  node_t *newNode = node_alloc(blk);
  int newblk_size = blk->end - blk->start + 1;
  int curblk_size;
  
  if(l->head == NULL){
    l->head = newNode;
  } else {
    prev = current = l->head;
    curblk_size = current->blk->end - current->blk->start + 1;

    if(newblk_size > curblk_size) {
      newNode->next = l->head;
      l->head = newNode;
      return;
    }

    while(current != NULL && newblk_size <= (current->blk->end - current->blk->start + 1)) {
      prev = current;
      current = current->next;
    }
    prev->next = newNode;
    newNode->next = current;
  }
}

/* ✅ Merge physically adjacent nodes */
void list_coalese_nodes(list_t *l){ 
  node_t *current = l->head;
  node_t *nextNode;

  while (current != NULL && current->next != NULL) {
    nextNode = current->next;

    if (current->blk->end + 1 == nextNode->blk->start) {
      current->blk->end = nextNode->blk->end;
      current->next = nextNode->next;
      free(nextNode->blk);
      free(nextNode);
    } else {
      current = current->next;
    }
  }
}

block_t* list_remove_from_back(list_t *l){
  block_t *value = NULL;
  if(l->head == NULL) return value;

  node_t *current = l->head;
  if(current->next == NULL) {
    value = current->blk;
    l->head = NULL;
    free(current);
  } else {
    while (current->next->next != NULL){
      current = current->next;
    }
    value = current->next->blk;
    free(current->next);
    current->next = NULL;
  }
  return value;
}

block_t* list_get_from_front(list_t *l) {
  if(l->head == NULL) return NULL;
  return l->head->blk; 
}

block_t* list_remove_from_front(list_t *l) { 
  if(l->head == NULL) return NULL;

  node_t *temp = l->head;
  block_t *value = temp->blk;
  l->head = temp->next;
  free(temp);
  return value; 
}

block_t* list_remove_at_index(list_t *l, int index) { 
  if(l->head == NULL) return NULL;
  if(index == 0) return list_remove_from_front(l);

  node_t *current = l->head;
  node_t *prev = NULL;
  int i = 0;

  while(current != NULL && i < index){
    prev = current;
    current = current->next;
    i++;
  }

  if(current == NULL) return NULL;

  prev->next = current->next;
  block_t *value = current->blk;
  free(current);
  return value;
}

bool compareBlks(block_t* a, block_t *b) {
  return (a->pid == b->pid && a->start == b->start && a->end == b->end);
}

bool compareSize(int a, block_t *b) {  
  return (a <= (b->end - b->start + 1));
}

bool comparePid(int a, block_t *b) {
  return (a == b->pid);
}

bool list_is_in(list_t *l, block_t* value) { 
  node_t *current = l->head;
  while(current != NULL){
    if(compareBlks(value, current->blk)) return true;
    current = current->next;
  }
  return false; 
}

block_t* list_get_elem_at(list_t *l, int index) { 
  int i = 0;
  node_t *current = l->head;
  while(current != NULL){
    if(i == index) return current->blk;
    current = current->next;
    i++;
  }
  return NULL;
}

int list_get_index_of(list_t *l, block_t* value){
  int i = 0;
  node_t *current = l->head;
  while (current != NULL){
    if (compareBlks(value, current->blk)) return i;
    current = current->next;
    i++;
  }
  return -1; 
}

/* ✅ Check if block of size or greater exists */
bool list_is_in_by_size(list_t *l, int Size){ 
  node_t *current = l->head;
  while(current != NULL){
    if(compareSize(Size, current->blk)) return true;
    current = current->next;
  }
  return false; 
}

/* ✅ Check if PID exists in list */
bool list_is_in_by_pid(list_t *l, int pid){ 
  node_t *current = l->head;
  while(current != NULL){
    if(comparePid(pid, current->blk)) return true;
    current = current->next;
  }
  return false;
}

int list_get_index_of_by_Size(list_t *l, int Size){
  int i = 0;
  node_t *current = l->head;
  while (current != NULL){
    if (compareSize(Size,current->blk)) return i;
    current = current->next;
    i++;
  }
  return -1; 
}

int list_get_index_of_by_Pid(list_t *l, int pid){
  int i = 0;
  node_t *current = l->head;
  while (current != NULL){
    if (comparePid(pid,current->blk)) return i;
    current = current->next;
    i++;
  }
  return -1; 
}
