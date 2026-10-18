#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    int stack_var = 0;
    int *heap_array = (int*)calloc(3, sizeof(int));

    // Allocation failed
    if (heap_array == NULL) 
    {
        printf("Heap_array calloc failed.\n");
        return -1;
    }

    // Test #1
    printf("=== 1. Дослідження адрес(stack VS heap) ===\n");
    printf("[STACK] Адреса змінної stack_var:\t%p\n", &stack_var);
    printf("[STACK] Адреса вказівника heap_array:\t%p\n", &heap_array);
    printf("[HEAP]  Адреса динамічного масиву:\t%p\n", heap_array);

    // Test #2
    // Pointer to hold old chunk of memory, if reallocation failed
    int* old_block = heap_array;
    
    heap_array = (int*)realloc(old_block, sizeof(int) * 5);
    
    // If realloc failed, then free previously allocated memory chunk and exit 
    if (heap_array == NULL) 
    {
        printf("Heap_array realloc failed.\n");
        free(old_block);
        return -1;
    }
    
    // Assigning values to heap_array elements
    for (int i = 0; i < 5; i++)
        heap_array[i] = (i + 1) *10;
    
    printf("=== 2. Стан масиву після realloc(stack VS heap) ===\n");
    printf("[HEAP]  Адреса масиву після realloc: \t%p\n", heap_array);
    
    // Printing element values and its addresses in memory
    for (int i = 0; i < 5; i++)
        printf("\theap_array[%d] = %d\t(Адреса елемента: %p)\n", i, heap_array[i], heap_array+i);
    
    // Free allocated memory before exit.
    free(heap_array);
    return 0;
}