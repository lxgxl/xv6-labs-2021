// Physical memory allocator, for user processes,
// kernel stacks, page-table pages,
// and pipe buffers. Allocates whole 4096-byte pages.

#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "riscv.h"
#include "defs.h"

void freerange(void *pa_start, void *pa_end);

extern char end[];  // first address after kernel.
                    // defined by kernel.ld.

#define PGREF(pa) (((uint64)pa - KERNBASE) / PGSIZE)
struct {
  int ref;
  struct spinlock lock;
} pgref[PGREF(PHYSTOP)];  // page reference

struct run {
  struct run *next;
};

struct {
  struct spinlock lock;
  struct run *freelist;
} kmem;

void lock_pgref(void *pa)
{
    acquire(&pgref[PGREF(pa)].lock);
}

void unlock_pgref(void *pa)
{
    release(&pgref[PGREF(pa)].lock);
}

int add_pgref(void *pa, int d, int lock)
{
  int ret;
  if (lock)
    acquire(&pgref[PGREF(pa)].lock);
  ret = (pgref[PGREF(pa)].ref += d);
  if (ret < 0)
    panic("panic: pgref < 0\n");
  if (lock)
    release(&pgref[PGREF(pa)].lock);
  return ret;
}

int inc_pgref(void *pa, int lock)
{
  return add_pgref(pa, 1, lock);
}

int dec_pgref(void *pa, int lock)
{
  return add_pgref(pa, -1, lock);
}

int get_pgref(void *pa, int lock)
{
  return add_pgref(pa, 0, lock);
}

void
kinit()
{
  initlock(&kmem.lock, "kmem");
  memset(pgref, 0, sizeof(pgref));
  freerange(end, (void*)PHYSTOP);
}

void
freerange(void *pa_start, void *pa_end)
{
  char *p;
  p = (char*)PGROUNDUP((uint64)pa_start);
  for (; p + PGSIZE <= (char *)pa_end; p += PGSIZE) {
    initlock(&pgref[PGREF(p)].lock, "pgref");
    inc_pgref(p, 0);  // after kfree it will be 0
    kfree(p);
  }
}

// Free the page of physical memory pointed at by v,
// which normally should have been returned by a
// call to kalloc().  (The exception is when
// initializing the allocator; see kinit above.)
void
kfree(void *pa)
{
  struct run *r;

  if(((uint64)pa % PGSIZE) != 0 || (char*)pa < end || (uint64)pa >= PHYSTOP)
    panic("kfree");

  // just return if page reference count more than 0 after decrease it
  if (dec_pgref(pa, 1) > 0)
    return;

  // Fill with junk to catch dangling refs.
  memset(pa, 1, PGSIZE);

  r = (struct run*)pa;

  acquire(&kmem.lock);
  r->next = kmem.freelist;
  kmem.freelist = r;
  release(&kmem.lock);
}

// Allocate one 4096-byte page of physical memory.
// Returns a pointer that the kernel can use.
// Returns 0 if the memory cannot be allocated.
void *
kalloc(void)
{
  struct run *r;

  acquire(&kmem.lock);
  r = kmem.freelist;
  if(r)
    kmem.freelist = r->next;
  release(&kmem.lock);

  if (r) {
    memset((char *)r, 5, PGSIZE);  // fill with junk
    // increase page reference
    inc_pgref(r, 1);
  }

  return (void*)r;
}
