#pragma once
#define MCUI_DECLARE_SORT(type, cmp) \
void MCUI_sort_heapify_##type(type arr[], int n, int cur) { \
    while(1) { \
        int max_idx = cur; \
        int l = 2*cur + 1, r = 2*cur +2; \
        if(l < n && cmp(arr[l], arr[max_idx]) > 0) \
            max_idx = l; \
        if(r < n && cmp(arr[r], arr[max_idx]) > 0) \
            max_idx = r; \
        if(cur != max_idx) { \
            type tmp = arr[cur]; \
            arr[cur] = arr[max_idx]; \
            arr[max_idx] = tmp; \
            cur = max_idx; \
        } \
        else return; \
    } \
} \
void MCUI_sort_##type(type arr[], int n) { \
    for(int i = n/2 - 1; i >= 0; i--) \
        MCUI_sort_heapify_##type(arr, n, i); \
    for(int i = n - 1; i > 0; i--) { \
        type tmp = arr[0]; \
        arr[0] = arr[i]; \
        arr[i] = tmp; \
        MCUI_sort_heapify_##type(arr, i, 0); \
    } \
} \