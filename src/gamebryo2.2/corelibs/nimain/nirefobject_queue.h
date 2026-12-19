#pragma once

// PC 0x009054a0 calls slot 5 with the message and locks the word after the vptr.
class ScrapHeapTaskQueue
{
  public:
    virtual void vfn_00() = 0;
    virtual void vfn_04() = 0;
    virtual void vfn_08() = 0;
    virtual void vfn_0c() = 0;
    virtual void vfn_10() = 0;
    virtual bool Enqueue(void*) = 0;
    volatile long lock = 0;
    bool QueueCall(void*);
};
