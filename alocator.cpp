#include <iostream>
#include <unistd.h>
#include <sys/mman.h>

struct block
{
    size_t ukuran;
    bool free;
    block *next;
};

block *freeList = nullptr;

block *reqSpace(block *last, size_t ukuran)
{
    block *kotak = (block *)sbrk(0);
    void *request = sbrk(sizeof(block) + ukuran);

    if (request == (void *)-1)
        return nullptr;
    if (last)
        last->next = kotak;

    kotak->ukuran = ukuran;
    kotak->free = false;
    kotak->next = nullptr;

    return kotak;
}

block *findFree(size_t ukuran)
{
    // awal dari heap
    block *curr = freeList;

    // travel block dari heap yang kita pesan buat cari yang kosong
    while (curr)
    {
        if (curr->free && curr->ukuran >= ukuran)
        {
            return curr;
        }
        curr = curr->next;
    }
    return nullptr;
}

block *myMalloc(size_t ukuran)
{
    if (ukuran == 0)
        return nullptr;

    block *kotak;

    // masih kosong ()
    if (!freeList)
    {
        kotak = reqSpace(nullptr, ukuran);
        if (!kotak)
            return nullptr;
        freeList = kotak;
    }
    else
    {
        // ada linkedlist nya
        // kita cari yang kosong
        // kalo gaada yang kosong kita req lagi pasang di terakhir
        // kalo ada kosong kita pake

        kotak = findFree(ukuran);
        if (!kotak)
        {
            block *last = freeList;
            while (last->next)
            {
                last = last->next;
            }
            kotak = reqSpace(last, ukuran);
        }
        else
        {
            kotak->free = false;
        }
    }
    return (kotak + 1);
}

void myFree(void *ptr)
{
    if (!ptr)
        return;
    block *minus1 = (block *)ptr - 1;
    minus1->free = true;

    if (minus1->next->free && minus1->next)
    {
        minus1 += sizeof(minus1->next) + minus1->ukuran;

        minus1->next = minus1->next->next;
    }
}
