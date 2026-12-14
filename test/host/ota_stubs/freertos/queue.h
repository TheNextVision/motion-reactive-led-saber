#pragma once
#include <deque>
#include <vector>
#include <cstring>
struct TestQueue { size_t limit, bytes; std::deque<std::vector<char>> items; };
using QueueHandle_t = TestQueue *;
inline QueueHandle_t xQueueCreate(size_t limit,size_t bytes) { return new TestQueue{limit,bytes,{}}; }
inline int xQueueSend(QueueHandle_t queue,const void *item,int) {
    if(queue->items.size()>=queue->limit)return 0;
    queue->items.emplace_back(static_cast<const char*>(item),static_cast<const char*>(item)+queue->bytes);return 1;
}
inline int xQueueReceive(QueueHandle_t queue,void *item,int) {
    if(queue->items.empty())return 0;
    memcpy(item,queue->items.front().data(),queue->bytes);queue->items.pop_front();return 1;
}
inline void vQueueDelete(QueueHandle_t queue) { delete queue; }
