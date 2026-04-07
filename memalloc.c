#define _GNU_SOURCE
#include <unistd.h>
#include <pthread.h>
#include <string.h>


typedef char ALIGN[16]; 
// size of payload, free status, and pointer to next block
union header {
    struct {
        size_t size;
        unsigned is_free;
        union header *next;
    }s;
    ALIGN stub;
};

typedef union header header_t;

// head and tail
header_t *head, *tail;

// global lock -> before action acquire the lock, after action: relase lock
pthread_mutex_t global_malloc_lock;

header_t *get_free_block(size_t size){
    header_t *curr=head;
    while(curr){
        if(curr->s.is_free && curr->s.size >= size) return curr;
        curr = curr->s.next;
    }
    return NULL;
}


void *malloc(size_t size){
    size_t total_size;
    void *block; 
    header_t *header;
    if(size==0) return NULL;

    // mutex mechanism 
    // search in the free list
    pthread_mutex_lock(&global_malloc_lock);
    header = get_free_block(size);
    if(header){
        header->s.is_free=0;
        pthread_mutex_unlock(&global_malloc_lock);
        // return the payload direction (what user will use not the header dir)
        return (void*)(header+1);
    }
    // no available block, req to OS
    total_size=sizeof(header_t)+size; // REM: header+payload!!!!
    block=sbrk(total_size); // expand heap in N bytes
    if(block==(void*)-1){ // if sbrk fails
        pthread_mutex_unlock(&global_malloc_lock);
        return NULL;
    }

    // header of the new block
    header=block;
    header->s.size=size;
    header->s.is_free=0;
    header->s.next=NULL;
    // insert
    if(!head) head=header;
    if(tail) tail->s.next= header;
    tail=header;
    pthread_mutex_unlock(&global_malloc_lock);
    return (void*)(header+1);
}



void free(void *block){
    header_t *header, *temp;
    void *progbreak;
    if(block==NULL) return;

    // lock
    pthread_mutex_lock(&global_malloc_lock);
    header = (header_t*)block-1; // rem: implicit cast from void to header_t 
    // dir. break program
    progbreak = sbrk(0);
    // is this the last block?
    if((char*)block + header->s.size == progbreak){
        if(head==tail){
            head=NULL; tail=NULL;
        }
        else{
            temp=head;
            while(temp){
                if(temp->s.next == tail){
                    temp->s.next = NULL;
                    tail = temp;
                }
                temp=temp->s.next;
            }
        }
        // free memory heap
        sbrk(0 - header->s.size - sizeof(header_t)); // free header+payload!!!
        pthread_mutex_unlock(&global_malloc_lock);
        return;
    }
    // this block isnt the last one
    header->s.is_free=1;    
    pthread_mutex_unlock(&global_malloc_lock);    
}

void *calloc(size_t n, size_t nsize){
    if(!n||!nsize) return NULL;
    size_t size = n*nsize;
    // check overflow
    if(nsize != size/n) return NULL;
    void* block = malloc(size);
    if(!block) return NULL;
    memset(block, 0, size);
    return block;
}

void *realloc(void* block,  size_t size){
    if(!block||!size) return malloc(size);
    header_t *header = (header_t*)block-1;
    void *new_block; 
    if(header->s.size >= size) return block;
    new_block=malloc(size);
    if(new_block){
        // thanks memcpy for so much srry for so little
        memcpy(new_block, block, header->s.size);
        free(block);
    }
    return new_block;
}
