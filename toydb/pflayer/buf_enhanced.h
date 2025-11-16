/* buf_enhanced.h: Enhanced buffer management header */
#ifndef BUF_ENHANCED_H
#define BUF_ENHANCED_H

extern void PF_SetBufferPoolSize(int size);
extern void PF_SetReplaceStrategy(int strategy); /* 0=LRU, 1=MRU */
extern int PF_GetBufferPoolSize();
extern int PFbufInternalAllocEnhanced(PFbpage **bpage, int (*writefcn)());

#endif /* BUF_ENHANCED_H */

