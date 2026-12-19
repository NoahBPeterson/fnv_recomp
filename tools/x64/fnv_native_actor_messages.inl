// PC 008c8190, 008c9a20, 008c9a50; one native pointer, two fixed-size words.
#include "ActorTaskManager.h"
#include <intrin.h>
#include <new>
#include <cstddef>

MobileObjectTaskletContext::MobileObjectTaskletContext()
    : eType(END), uiObjectCount(0), pObject(nullptr) {}
MobileObjectTaskletContext::MobileObjectTaskletContext(unsigned int count)
    : eType(START), uiObjectCount(count), pObject(nullptr) {}
MobileObjectTaskletContext::MobileObjectTaskletContext(MobileObject* object)
    : eType(EXECUTE), uiObjectCount(0), pObject(object) {}
MobileObjectTaskletContext::~MobileObjectTaskletContext() = default;

namespace {
using Message = MobileObjectTaskletContext;
using MessageNode = BSTFreeListElem<Message>;
using MessagePool = BSTFreeList<Message>;
using MessageQueue = BSTCommonLLMessageQueue<Message>;

static_assert(offsetof(Message, pObject) == 8 && sizeof(Message) == 8 + sizeof(void*));
static_assert(alignof(MessageNode) >= alignof(Message));
static_assert(offsetof(MessageNode, pNext) == sizeof(Message));
static_assert(sizeof(MessageQueue) == (sizeof(void*) == 4 ? 20 : 40));

struct MessageLock {
    volatile long* word;
    explicit MessageLock(unsigned& value) : word(reinterpret_cast<volatile long*>(&value)) {
        while (_InterlockedCompareExchange(word, 1, 0))
            _mm_pause();
    }
    ~MessageLock() { _InterlockedExchange(word, 0); }
};
}

LockPrimitive::LockPrimitive() : m_uiLockState(0) {}
LockPrimitive::~LockPrimitive() = default;

template<> BSTFreeListElem<Message>::BSTFreeListElem() : pNext(nullptr) {}
template<> BSTFreeListElem<Message>::~BSTFreeListElem() = default;
template<> BSTFreeList<Message>::BSTFreeList() : m_uiLockState(0), pFree(nullptr) {}
template<> BSTFreeList<Message>::~BSTFreeList() = default;

// PC 008ca680. Link all elements before the first enqueue. Returned nodes
// belong to the pool shared by all six jobs, not to the individual queue.
template<> BSTStaticFreeList<Message, 4096>::BSTStaticFreeList() {
    for (auto& node : kElems) {
        node.pNext = pFree;
        pFree = &node;
    }
}
template<> BSTStaticFreeList<Message, 4096>::~BSTStaticFreeList() = default;

MessageQueue::BSTCommonLLMessageQueue(MessagePool* pool)
    : pSizeClassFreeList(pool), pHead(nullptr), m_ppTailLink(&pHead) {}

MessageQueue::~BSTCommonLLMessageQueue() {
    Message pending;
    while (TryPop(pending)) {}
}

// The producer only submits complete batches. A failed push cannot wait
// for a consumer that hasn't been signaled yet.
bool MessageQueue::Push(const Message& message) { return TryPush(message); }
bool MessageQueue::Pop(Message& message) { return TryPop(message); }
bool MessageQueue::TryPush(const Message& message) {
    MessageLock lock(kLock.m_uiLockState);
    return EnqueueMessage(message);
}
bool MessageQueue::TryPop(Message& message) {
    MessageLock lock(kLock.m_uiLockState);
    return RemoveMessage(message);
}

// PC 008ca5a0 / 008ca620. Always lock queue before pool; the next link
// is separate from the aligned raw storage for the message.
bool MessageQueue::EnqueueMessage(const Message& message) {
    auto* pool = pSizeClassFreeList;
    if (!pool) return false;
    MessageNode* node;
    {
        MessageLock guard(pool->m_uiLockState);
        node = pool->pFree;
        if (!node) return false;
        pool->pFree = node->pNext;
    }
    ::new (node->kRawElem) Message(message);
    node->pNext = nullptr;
    *m_ppTailLink = node;
    m_ppTailLink = &node->pNext;
    return true;
}

bool MessageQueue::RemoveMessage(Message& message) {
    auto* node = pHead;
    if (!node)
        return false;
    auto* payload = reinterpret_cast<Message*>(node->kRawElem);
#if defined(__cpp_lib_launder)
    payload = std::launder(payload);
#endif
    message = *payload;
    payload->~Message();
    pHead = node->pNext;
    if (!pHead)
        m_ppTailLink = &pHead;
    MessageLock guard(pSizeClassFreeList->m_uiLockState);
    node->pNext = pSizeClassFreeList->pFree;
    pSizeClassFreeList->pFree = node;
    return true;
}
