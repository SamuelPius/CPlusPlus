/* CSCOMPID.H - Component ID definitions. */

#if !defined(CS_GEN_COMPID_TABLE)
/*
 * component mnemonic definitions.
 */
#define  AM  0       /*    Archive Manager              */
#define  CL  1       /*    Canopy Light System          */
#define  CR  2       /*                                 */
#define  CS  3       /*    Common Services              */
#define  CT  4       /*    Controller                   */
#define  CW  5       /*    Card Writer                  */
#define  DB  6       /*    SQL Library                  */
#define  FT  7       /*    File transfer                */
#define  GT  8       /*    Gate                         */
#define  LC  9       /*    Lane Controller              */
#define  LM  10      /*    Lane Controller Manager      */
#define  LP  11      /*    Loops                        */
#define  LT  12      /*    Lane Traffic                 */
#define  MC  13      /*    Magenetic Card Reader        */
#define  MD  14      /*    Maint Dispatch (Pager)       */
#define  MH  15      /*    Message Handler              */
#define  ML  16      /*    MLT                          */
#define  MM  17      /*    Display Manager - MOMS       */
#define  PA  18      /*    Payment Authorization        */
#define  PT  19      /*    Patron Toll Display          */
#define  RE  20      /*    Restore                      */
#define  RP  21      /*    Receipt Printer              */
#define  RT  22      /*    Real-Time Monitors           */
#define  RW  23      /*    Report Writer                */
#define  SC  24      /*    AVI Service Center           */
#define  SJ  25      /*    Summary Jobs                 */
#define  SM  26      /*    Security Monitor             */
#define  SN  27      /*    Sonic Sensor                 */
#define  TD  28      /*    TCT (Orlando)                */
#define  TM  29      /*    Time Monitor                 */
#define  TP  30      /*    Trans Processor              */
#define  TR  31      /*    Treadles                     */
#define  TS  32      /*    Display Manager - TMS        */
#define  UM  33      /*    UPS Monitor                  */
#define  VA  34      /*    Violation Alarm              */
#define  VS  35      /*    VSR Manager                  */
#define  WM  36      /*    Window Manager               */
#define  TC  37      /*    TCT (Massport)               */
#define  MS  38      /*    Variable Message Sign        */
#define  AV  39      /*    Automatic Vehicle Id.        */
#define  VE  40      /*    Vehicle Enforcement          */
#define  AC  41      /*    ACM */
#define  DA  42      /*    Detailed Audit Report Mgr.   */
#define  DT  43      /*    DA for Test (VAX Tran Dumper) */
#define  TA  44      /*    Time ACTS Access lib */
#define  SI  45      /*    Security Inputs (PASS2) */
#define  DM  46      /*    DMV interface task */
#define  FX  47      /*    File Transfer on LC */
#define  BD  48      /* Bit Driver */
#define  CF  49      /* config file */
#define  DP  50      /* Daily Processor */
#define  NP  51      /* Network Processor */
#define  FR  52      /* External File interface task */
#define  CC  53      /* Credit card station  */
#define  SP  54      /* Smart Protocol Driver */
#define  VM  55      /* Vdot Variable Message Sign */
#define  BR  56      /* BarCode Reader */
#define  XX  57
#define MAX_COMPONENTS 60

#else

/*************************************************************************
 * Component identification table - included in CSINIT.C.
 *************************************************************************
 */
struct comp_table CompIdTable[] = {
    { AM, "AM", 0, 0, 0 },              /* Archive Manager              */
    { CL, "CL", 0, 0, 0 },              /* Canopy Light System          */
    { CR, "CR", 0, 0, 0 },              /* Card Reader                  */
    { CS, "CS", 0, 0, 0 },              /* Common Services              */
    { CT, "CT", 0, 0, 0 },              /* Controller                   */
    { CW, "CW", 0, 0, 0 },              /* Card Writer                  */
    { DB, "DB", 0, 0, 0 },              /* SQL Library                  */
    { FT, "FT", 0, 0, 0 },              /* File transfer                */
    { GT, "GT", 0, 0, 0 },              /* Gate                         */
    { LC, "LC", 0, 0, 0 },              /* Lane Controller              */
    { LM, "LM", 0, 0, 0 },              /* Lane Controller Manager      */
    { LP, "LP", 0, 0, 0 },              /* Loops                        */
    { LT, "LT", 0, 0, 0 },              /* Lane Traffic                 */
    { MC, "MC", 0, 0, 0 },              /* Magnetic Card Reader         */
    { MD, "MD", 0, 0, 0 },              /* Maint Dispatch (Pager)       */
    { MH, "MH", 0, 0, 0 },              /* Message Handler              */
    { ML, "ML", 0, 0, 0 },              /* MLT                          */
    { MM, "MM", 0, 0, 0 },              /* Display Manager - MOMS       */
    { PA, "PA", 0, 0, 0 },              /* Payment Authorization        */
    { PT, "PT", 0, 0, 0 },              /* Patron Toll Display          */
    { RE, "RE", 0, 0, 0 },              /* Restore                      */
    { RP, "RP", 0, 0, 0 },              /* Receipt Printer              */
    { RT, "RT", 0, 0, 0 },              /* Real-Time Monitors           */
    { RW, "RW", 0, 0, 0 },              /* Report Writer                */
    { SC, "SC", 0, 0, 0 },              /* AVI Service Center           */
    { SJ, "SJ", 0, 0, 0 },              /* Summary Jobs                 */
    { SM, "SM", 0, 0, 0 },              /* Security Monitor             */
    { SN, "SN", 0, 0, 0 },              /* Sonic Sensor                 */
    { TD, "TD", 0, 0, 0 },              /* TCT (Orlando)                */
    { TM, "TM", 0, 0, 0 },              /* Time Monitor                 */
    { TP, "TP", 0, 0, 0 },              /* Trans Processor              */
    { TR, "TR", 0, 0, 0 },              /* Treadle                      */
    { TS, "TS", 0, 0, 0 },              /* Display Manager - TMS        */
    { UM, "UM", 0, 0, 0 },              /* UPS Monitor                  */
    { VA, "VA", 0, 0, 0 },              /* Violation Alarm              */
    { VS, "VS", 0, 0, 0 },              /* VSR Manager                  */
    { WM, "WM", 0, 0, 0 },              /* Window Manager               */
    { TC, "TC", 0, 0, 0 },              /* TCT (Massport)               */
    { MS, "MS", 0, 0, 0 },              /* Variable Message Sign        */
    { AV, "AV", 0, 0, 0 },              /* Automatic Vehicle Id.        */
    { VE, "VE", 0, 0, 0 },              /* Vehicle Enforcement          */
    { AC, "AC", 0, 0, 0 },              /* ACM          */
    { DA, "DA", 0, 0, 0 },              /* Detailed Audit               */
    { DT, "DT", 0, 0, 0 },              /* VAX Trans. Dumper (DATEST)   */
    { TA, "TA", 0, 0, 0 },              /* Time ACTS Access lib */
    { SI, "SI", 0, 0, 0 },              /* Security Inputs (PASS2) */
    { DM, "DM", 0, 0, 0 },              /* DMV interface task */
    { FX, "FX", 0, 0, 0 },              /* File Transfer on LC */
    { BD, "BD", 0, 0, 0 },              /* Bit Driver */
    { CF, "CF", 0, 0, 0 },              /* ConFiguration */
    { DP, "DP", 0, 0, 0 },              /* Daily (transaction) Processor */
    { NP, "NP", 0, 0, 0 },              /* Network (transaction) Processor */
    { FR, "FR", 0, 0, 0 },              /* External File interface task */
    { CC, "CC", 0, 0, 0 },              /* Credit card station */
    { SP, "SP", 0, 0, 0 },              /* Smart Protocol Driver */
    { VM, "VM", 0, 0, 0 },              /* Vdot Variable Message Sign */
    { BR, "BR", 0, 0, 0 },              /* Barcode Reader Driver */
    { XX, "XX", 0, 0, 0 }
} ;
#define N_COMPONENT_ENTRIES ((sizeof CompIdTable)/(sizeof CompIdTable[0]))

#if 0
/*
 * we'd like to make this test, but of course the preprocessor is way too
 * stupid for that!
 */
#if N_COMPONENT_ENTRIES==MAX_COMPONENTS
#else
#error Number of components in CS_DEFS.H out of sync with CompIdTable!!
#endif
#endif

#endif  /* !defined(CS_GEN_COMPID_TABLE) */
