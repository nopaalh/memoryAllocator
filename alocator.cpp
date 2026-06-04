#include <iostream>
#include <cstring>
#include <limits>
#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif

struct block
{
    size_t ukuran;
    bool free;
    block *next;
};

block *freeList = nullptr;

size_t align8(size_t ukuran)
{
    return (ukuran + 7) & ~7;
}

block *ambilBlock(void *ptr)
{
    return (block *)ptr - 1;
}

block *reqSpace(block *last, size_t ukuran)
{
#ifdef _WIN32
    block *kotak = (block *)VirtualAlloc(nullptr, sizeof(block) + ukuran, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!kotak)
        return nullptr;
#else
    block *kotak = (block *)sbrk(0);
    void *request = sbrk(sizeof(block) + ukuran);

    if (request == (void *)-1)
        return nullptr;
#endif

    if (last)
        last->next = kotak;

    kotak->ukuran = ukuran;
    kotak->free = false;
    kotak->next = nullptr;

    return kotak;
}

void splitBlock(block *kotak, size_t ukuran)
{
    if (kotak->ukuran <= ukuran + sizeof(block))
        return;

    block *sisa = (block *)((char *)(kotak + 1) + ukuran);
    sisa->ukuran = kotak->ukuran - ukuran - sizeof(block);
    sisa->free = true;
    sisa->next = kotak->next;

    kotak->ukuran = ukuran;
    kotak->next = sisa;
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

void gabungFreeBlock()
{
    block *curr = freeList;

    while (curr && curr->next)
    {
        block *alamatSetelahCurr = (block *)((char *)(curr + 1) + curr->ukuran);

        if (curr->free && curr->next->free && alamatSetelahCurr == curr->next)
        {
            curr->ukuran += sizeof(block) + curr->next->ukuran;
            curr->next = curr->next->next;
        }
        else
        {
            curr = curr->next;
        }
    }
}

void *myMalloc(size_t ukuran)
{
    if (ukuran == 0)
        return nullptr;

    if (ukuran > std::numeric_limits<size_t>::max() - 7)
        return nullptr;

    ukuran = align8(ukuran);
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
            if (!kotak)
                return nullptr;
        }
        else
        {
            splitBlock(kotak, ukuran);
            kotak->free = false;
        }
    }
    return (kotak + 1);
}

void myFree(void *ptr)
{
    if (!ptr)
        return;
    block *kotak = ambilBlock(ptr);
    kotak->free = true;

    gabungFreeBlock();
}

void *myCalloc(size_t jumlah, size_t ukuran)
{
    if (jumlah != 0 && ukuran > std::numeric_limits<size_t>::max() / jumlah)
        return nullptr;

    size_t total = jumlah * ukuran;
    void *ptr = myMalloc(total);

    if (ptr)
        std::memset(ptr, 0, total);

    return ptr;
}

void *myRealloc(void *ptr, size_t ukuranBaru)
{
    if (!ptr)
        return myMalloc(ukuranBaru);

    if (ukuranBaru == 0)
    {
        myFree(ptr);
        return nullptr;
    }

    if (ukuranBaru > std::numeric_limits<size_t>::max() - 7)
        return nullptr;

    ukuranBaru = align8(ukuranBaru);
    block *kotakLama = ambilBlock(ptr);

    if (kotakLama->ukuran >= ukuranBaru)
    {
        splitBlock(kotakLama, ukuranBaru);
        return ptr;
    }

    void *ptrBaru = myMalloc(ukuranBaru);
    if (!ptrBaru)
        return nullptr;

    std::memcpy(ptrBaru, ptr, kotakLama->ukuran);
    myFree(ptr);

    return ptrBaru;
}

int main()
{
    int *angka = (int *)myMalloc(5 * sizeof(int));
    if (!angka)
        return 1;

    for (int i = 0; i < 5; i++)
    {
        angka[i] = (i + 1) * 10;
    }

    std::cout << "Isi myMalloc: ";
    for (int i = 0; i < 5; i++)
    {
        std::cout << angka[i] << " ";
    }
    std::cout << '\n';

    angka = (int *)myRealloc(angka, 8 * sizeof(int));
    if (!angka)
        return 1;

    for (int i = 5; i < 8; i++)
    {
        angka[i] = (i + 1) * 10;
    }

    std::cout << "Isi setelah myRealloc: ";
    for (int i = 0; i < 8; i++)
    {
        std::cout << angka[i] << " ";
    }
    std::cout << '\n';

    myFree(angka);

    int *nol = (int *)myCalloc(5, sizeof(int));
    if (!nol)
        return 1;

    std::cout << "Isi myCalloc: ";
    for (int i = 0; i < 5; i++)
    {
        std::cout << nol[i] << " ";
    }
    std::cout << '\n';

    myFree(nol);

    return 0;
}
