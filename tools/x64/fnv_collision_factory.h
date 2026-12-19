#pragma once
#include "hkReferencedObject.h"

class hkpCollidable;
class hkpCollisionInput;
class hkpContactMgr;
class hkpCollisionAgent;
hkpCollisionAgent* hkpNullAgent_getNullAgent();

class hkpContactMgrFactory : public hkReferencedObject
{
public:
    virtual hkpContactMgr* createContactMgr(const hkpCollidable&, const hkpCollidable&,
                                            const hkpCollisionInput&) = 0;
};
