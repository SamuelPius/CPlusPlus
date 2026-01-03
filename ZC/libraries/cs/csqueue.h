/* CSQUEUE.H - Common Services queue manipulation definitions. */

#ifndef _CSQUEUE_H_DEFINED
#define _CSQUEUE_H_DEFINED

#if !defined(NOS)
#define  ARCS_QUEUES_SELF_RELATIVE
#if defined(VMS)
#define  QUEUE_ADDRESS_MODULUS 8
#endif
#else
#undef   ARCS_QUEUES_SELF_RELATIVE
#undef   QUEUE_ADDRESS_MODULUS
#endif
/*
 * for self-relative queues, the linkage is in the form of signed longwords.
 * otherwise the linkage is just a QUEUE *.
 */
typedef struct queue QUEUE ;
struct queue  {
#if defined(ARCS_QUEUES_SELF_RELATIVE)
    long    lNext  PACKED ;
    long    lPrev  PACKED ;
#else
    QUEUE   *pNext  PACKED ;
    QUEUE   *pPrev  PACKED ;
#endif
} ;

/*
 * interlocked fifo insertion at tail and removal at head macros.
 */
#define Q_INSERT_FIFO_TAIL(_plhd,_pe)  \
    vCsQInsTailInt((QUEUE *)(_plhd),(QUEUE *)(_pe))
#define Q_INSERT_FIFO_HEAD(_plhd,_pe)  \
    vCsQInsHeadInt((QUEUE *)(_plhd),(QUEUE *)(_pe))
#define Q_REMOVE_FIFO_HEAD(_plhd,_ppe) \
    bCsQRemHeadInt((QUEUE *)(_plhd),(QUEUE **)(_ppe))

#define PTR_NORM(x)

#ifndef ARCS_QUEUES_SELF_RELATIVE
/*
 * queues are not self-relative - ie, the linkage is by virtual address.
 */
#define VA_TO_QP(_qe,_va)  ((QUEUE *)(_va))
#define QP_TO_VA(_qe,_qp)  ((QUEUE *)(_qp))
#define Q_NEXT(_qe)        (((QUEUE *)(_qe))->pNext)
#define Q_PREV(_qe)        (((QUEUE *)(_qe))->pPrev)
/*
 * delete an entry from a doubly linked list.
 */
#define Q_DELETE_ENTRY_D(_pEntry)  \
    (_pEntry)->pPrev->pNext = (_pEntry)->pNext ;  \
    (_pEntry)->pNext->pPrev = (_pEntry)->pPrev


#if defined(NOS)
/*
 * stuff for normalizing far pointers.
 */
struct __F_PTR  {
    unsigned   o  PACKED ;                             /* offset */
    unsigned   s  PACKED ;                             /* segment */
} ;
#define __PTR_NORM(x)  (x)->s+=(((x)->o)>>4) ; (x)->o&=0xf
#undef PTR_NORM
#define PTR_NORM(x)  __PTR_NORM((struct __F_PTR *)(&(x)))
#endif  /* defined(NOS) */

#else
/*
 * queues are self-relative.  that means that the linkage is in the form
 * of a longword offset from the current queue entry.
 */
#define VA_TO_QP(_qe,_va)  ((long)((char *)(_va)-((char *)(_qe))))
#define QP_TO_VA(_qe,_qp)  ((QUEUE *)(((char *)(_qe))+(_qp)))
#define Q_NEXT(_qe)        (((QUEUE *)(_qe))->lNext)
#define Q_PREV(_qe)        (((QUEUE *)(_qe))->lPrev)

#endif  /* !ARCS_QUEUES_SELF_RELATIVE */

#if defined(QUEUE_ADDRESS_MODULUS)

#define QUEUE_ALIGN(_plhd)  (void *) \
    ((((int)_plhd)+(QUEUE_ADDRESS_MODULUS-1))&(~(QUEUE_ADDRESS_MODULUS-1)))
#define DEF_Q_ENTRY(_t,_n)  char _n[(sizeof (_t))+QUEUE_ADDRESS_MODULUS]
#define PTR_Q_ENTRY(_p,_n)  _p = QUEUE_ALIGN(_n)

#else  /* no need to align queues. */

#define QUEUE_ALIGN(_plhd) (_plhd)
#define DEF_Q_ENTRY(_t,_n)  _t _n
#define PTR_Q_ENTRY(_p,_n)  _p = (void *)(&(_n)) ; PTR_NORM(_p)

#endif  /* defined(QUEUE_ADDRESS_MODULUS) */
                          
#define QUEUE_INIT(_lh) Q_NEXT(_lh) = Q_PREV(_lh) = VA_TO_QP(_lh,_lh)
#define Q_GET_NEXT(_qe)  ((void *)QP_TO_VA((_qe),Q_NEXT(_qe)))
#define Q_GET_PREV(_qe)  ((void *)QP_TO_VA((_qe),Q_PREV(_qe)))
#define Q_SET_NEXT(_ql,_qe) Q_NEXT(_ql) = VA_TO_QP((_ql),(_qe))
#define Q_SET_PREV(_ql,_qe) Q_PREV(_ql) = VA_TO_QP((_ql),(_qe))

#endif  /* _CSQUEUE_H_DEFINED */
