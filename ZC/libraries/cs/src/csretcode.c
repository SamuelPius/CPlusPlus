#ifdef FILE_PROLOG
**************************************************************************
*-  File: csretcode.c - Common Services RETCODE conversion functions
**************************************************************************
*   Copyright (c) 2003 TransCore.  All rights reserved.
*
*-  Description:
*       This file contains functions which convert the STATUS and REASON
*       portions of a RETCODE to a string containing the defined name.
*
*+  Revision History:
*       09-Jan-2003 M. Monaco       - Original Code    
*  
**************************************************************************
#endif

#include "cs.h"

CHAR *
sCsStatus(
    RETCODE         rRetCode
) {
    UWORD           uwStatus = STATUS( rRetCode ) ;
    static CHAR     sStatus[20] ;
    CHAR            *sResult ;

    switch ( uwStatus ) {
        case CS_STATUS_SUCCESS : {
            sResult = "CS_STATUS_SUCCESS" ;
            break ;
        }
        case CS_STATUS_WARNING : {
            sResult = "CS_STATUS_WARNING" ;
            break ;
        }
        case CS_STATUS_ERROR : {
            sResult = "CS_STATUS_ERROR" ;
            break ;
        }
        case CS_STATUS_SEVERE : {
            sResult = "CS_STATUS_SEVERE" ;
            break ;
        }
        case CS_STATUS_FATAL : {
            sResult = "CS_STATUS_FATAL" ;
            break ;
        }
        default : {
            sprintf( sStatus, "%u (0x%04X)", uwStatus, uwStatus ) ;
            sResult = sStatus ;
            break ;
        }
    }
    return( sResult ) ;
}

CHAR *
sCsReason(
    RETCODE         rRetCode
) {
    static const struct {
        UWORD       uwReason ;
        CHAR        *sReasonName ;
    } Names[] = {
        { CS_REASON_UNSPECIFIED,           "CS_REASON_UNSPECIFIED"           },  /* 0000 */
        { CS_ARCS_INIT_COMPLETE,           "CS_ARCS_INIT_COMPLETE"           },  /* 2000 */
        { CS_ARCS_PROC_COMPLETE,           "CS_ARCS_PROC_COMPLETE"           },  /* 2001 */
        { CS_MEMORY_STAT,                  "CS_MEMORY_STAT"                  },  /* 2002 */
        { CS_TEXT_NOT_FOUND,               "CS_TEXT_NOT_FOUND"               },  /* 2003 */
        { CS_INIT_DUPE_CALL,               "CS_INIT_DUPE_CALL"               },  /* 2004 */
        { CS_FAILED_MEMORY_ALLOCATION,     "CS_FAILED_MEMORY_ALLOCATION"     },  /* 2005 */
        { CS_NO_MH_SHMEM,                  "CS_NO_MH_SHMEM"                  },  /* 2006 */
        { CS_REASON_LOCKSTAT_BAD,          "CS_REASON_LOCKSTAT_BAD"          },  /* 2007 */
        { CS_REASON_MH_OPEN_FAILED,        "CS_REASON_MH_OPEN_FAILED"        },  /* 2008 */
        { CS_REASON_NULL_POINTER,          "CS_REASON_NULL_POINTER"          },  /* 2009 */

        { CS_ARCS_MSG_NOT_FOUND,           "CS_ARCS_MSG_NOT_FOUND"           },  /* 2020 */
        { CS_MSGERR_RECURSIVE,             "CS_MSGERR_RECURSIVE"             },  /* 2021 */
        { CS_MSGERR_INSERT_OMITTED,        "CS_MSGERR_INSERT_OMITTED"        },  /* 2022 */
        { CS_MSGERR_INSERT_SYNTAX_ERROR,   "CS_MSGERR_INSERT_SYNTAX_ERROR"   },  /* 2023 */
        { CS_MSGERR_MESSAGE_TOO_LONG,      "CS_MSGERR_MESSAGE_TOO_LONG"      },  /* 2024 */
        { CS_MSGERR_INSERT_NOT_USED,       "CS_MSGERR_INSERT_NOT_USED"       },  /* 2025 */

        { CS_CONFIG_NO_GETFIRST,           "CS_CONFIG_NO_GETFIRST"           },  /* 2030 */
        { CS_CONFIG_OPEN_ERR,              "CS_CONFIG_OPEN_ERR"              },  /* 2031 */
        { CS_CONFIG_IO_PARM_MISSING,       "CS_CONFIG_IO_PARM_MISSING"       },  /* 2032 */
        { CS_CONFIG_DEBUG_PARM_MISSING,    "CS_CONFIG_DEBUG_PARM_MISSING"    },  /* 2033 */
        { CS_CONFIG_DEBUG_COMPONENT,       "CS_CONFIG_DEBUG_COMPONENT"       },  /* 2034 */
        { CS_CONFIG_DEBUG_TYPE,            "CS_CONFIG_DEBUG_TYPE"            },  /* 2035 */
        { CS_CONFIG_DID_NOT_FIND_KEYWORD,  "CS_CONFIG_DID_NOT_FIND_KEYWORD"  },  /* 2036 */

        { CS_SYSCALL_ENOENT,               "CS_SYSCALL_ENOENT"               },  /* 2050 */
        { CS_SYSCALL_ENOMEM,               "CS_SYSCALL_ENOMEM"               },  /* 2051 */
        { CS_SYSCALL_E2BIG,                "CS_SYSCALL_E2BIG"                },  /* 2052 */
        { CS_SYSCALL_ENOEXEC,              "CS_SYSCALL_ENOEXEC"              },  /* 2053 */
        { CS_SYSCALL_LAT_ABORT,            "CS_SYSCALL_LAT_ABORT"            },  /* 2054 */
        { CS_SYSCALL_UNKNOWN,              "CS_SYSCALL_UNKNOWN"              },  /* 2055 */
        { CS_SYSCALL_CMDERR,               "CS_SYSCALL_CMDERR"               },  /* 2056 */

        { CS_IOERR_INVALID_ARCS_NUM,       "CS_IOERR_INVALID_ARCS_NUM"       },  /* 2100 */
        { CS_IOERR_CLOSE,                  "CS_IOERR_CLOSE"                  },  /* 2101 */
        { CS_IOERR_WRITE,                  "CS_IOERR_WRITE"                  },  /* 2102 */
        { CS_IOERR_INVALID_OPENMODE,       "CS_IOERR_INVALID_OPENMODE"       },  /* 2103 */
        { CS_IOERR_INVALID_FILETYPE,       "CS_IOERR_INVALID_FILETYPE"       },  /* 2104 */
        { CS_IOERR_IOCONTROL_ALLOC,        "CS_IOERR_IOCONTROL_ALLOC"        },  /* 2105 */
        { CS_IOERR_SEEK_FAILURE,           "CS_IOERR_SEEK_FAILURE"           },  /* 2106 */
        { CS_IOERR_FILE_OPENED,            "CS_IOERR_FILE_OPENED"            },  /* 2107 */
        { CS_IOERR_EOF,                    "CS_IOERR_EOF"                    },  /* 2108 */
        { CS_IOERR_IOERR,                  "CS_IOERR_IOERR"                  },  /* 2109 */
        { CS_IOERR_ARCSFILE_ALLOC,         "CS_IOERR_ARCSFILE_ALLOC"         },  /* 2110 */
        { CS_IOERR_GETPOS,                 "CS_IOERR_GETPOS"                 },  /* 2111 */
        { CS_IOERR_SETPOS,                 "CS_IOERR_SETPOS"                 },  /* 2112 */
        { CS_IOERR_GETS,                   "CS_IOERR_GETS"                   },  /* 2113 */
        { CS_IOERR_ALLOC_FILENAME,         "CS_IOERR_ALLOC_FILENAME"         },  /* 2114 */
        { CS_IOERR_OPEN_FAILURE,           "CS_IOERR_OPEN_FAILURE"           },  /* 2115 */
        { CS_IOERR_OPEN_WITH_RETRY_FAILED, "CS_IOERR_OPEN_WITH_RETRY_FAILED" },  /* 2116 */
        { CS_IOERR_ACCESS_TYPE,            "CS_IOERR_ACCESS_TYPE"            },  /* 2117 */
        { CS_IOERR_SIZE_FAILURE,           "CS_IOERR_SIZE_FAILURE"           },  /* 2118 */
        { CS_IOERR_FLUSH_FAILURE,          "CS_IOERR_FLUSH_FAILURE"          },  /* 2119 */

        { CS_M_TOKEN_EXCESS_TOKENS,        "CS_M_TOKEN_EXCESS_TOKENS"        },  /* 2131 */
        { CS_M_TOKEN_KEYWORD_NOT_FOUND,    "CS_M_TOKEN_KEYWORD_NOT_FOUND"    },  /* 2132 */
        { CS_M_TOKEN_REQ_VALUE_MISSING,    "CS_M_TOKEN_REQ_VALUE_MISSING"    },  /* 2133 */
        { CS_M_TOKEN_ILLEGAL_TOKEN,        "CS_M_TOKEN_ILLEGAL_TOKEN"        },  /* 2134 */
        { CS_M_TOKEN_ILLEGAL_ZERO_VALUE,   "CS_M_TOKEN_ILLEGAL_ZERO_VALUE"   },  /* 2135 */
        { CS_M_TOKEN_BELOW_BOUNDS_MOD,     "CS_M_TOKEN_BELOW_BOUNDS_MOD"     },  /* 2136 */
        { CS_M_TOKEN_ABOVE_BOUNDS_MOD,     "CS_M_TOKEN_ABOVE_BOUNDS_MOD"     },  /* 2137 */
        { CS_M_TOKEN_UNREC_BOOLEAN_VALUE,  "CS_M_TOKEN_UNREC_BOOLEAN_VALUE"  },  /* 2138 */
        { CS_M_TOKEN_TOO_LONG_TRUNCATED,   "CS_M_TOKEN_TOO_LONG_TRUNCATED"   },  /* 2139 */
        { CS_M_TOKEN_CONFIG_FILE_ERROR,    "CS_M_TOKEN_CONFIG_FILE_ERROR"    },  /* 2140 */

        { CS_REASON_ABORT,                 "CS_REASON_ABORT"                 },  /* 2160 */
        { CS_REASON_CONNECTFAIL,           "CS_REASON_CONNECTFAIL"           },  /* 2161 */
        { CS_REASON_INVALID_ITEM_SIZE,     "CS_REASON_INVALID_ITEM_SIZE"     },  /* 2162 */
        { CS_REASON_INVALID_LOGIN,         "CS_REASON_INVALID_LOGIN"         },  /* 2163 */
        { CS_REASON_LINKABORT,             "CS_REASON_LINKABORT"             },  /* 2164 */
        { CS_REASON_LINKDISCONNECT,        "CS_REASON_LINKDISCONNECT"        },  /* 2165 */
        { CS_REASON_LINKEXIT,              "CS_REASON_LINKEXIT"              },  /* 2166 */
        { CS_REASON_UNKNOWN_TRANSPORT_TYPE,"CS_REASON_UNKNOWN_TRANSPORT_TYPE"},  /* 2167 */
        { CS_REASON_UNKNOWN_NODE,          "CS_REASON_UNKNOWN_NODE"          },  /* 2168 */

        { CS_REASON_TIME_SERVICES_UNINI,   "CS_REASON_TIME_SERVICES_UNINI"   },  /* 2170 */
        { CS_REASON_SYSTEM_SERVICE_ERROR,  "CS_REASON_SYSTEM_SERVICE_ERROR"  },  /* 2171 */
        { CS_REASON_SET_SYSTEM_CLOCK_ERR,  "CS_REASON_SET_SYSTEM_CLOCK_ERR"  },  /* 2172 */
        { CS_REASON_FAILED_TIME_SERV_INIT, "CS_REASON_FAILED_TIME_SERV_INIT" },  /* 2173 */
        { CS_REASON_UNKNOWN_ERROR_CODE,    "CS_REASON_UNKNOWN_ERROR_CODE"    },  /* 2174 */
        { CS_REASON_INVALID_DEVICE_NAME,   "CS_REASON_INVALID_DEVICE_NAME"   },  /* 2175 */
        { CS_REASON_DEVICE_ALLOCATED,      "CS_REASON_DEVICE_ALLOCATED"      },  /* 2176 */
        { CS_REASON_DLSTTZ_SET_ERROR,      "CS_REASON_DLSTTZ_SET_ERROR"      },  /* 2177 */

        { CS_REASON_LOCK_ERROR,            "CS_REASON_LOCK_ERROR"            },  /* 2188 */
        { CS_REASON_FAILED_EVENT_GET,      "CS_REASON_FAILED_EVENT_GET"      },  /* 2189 */
        { CS_REASON_NO_EVENT,              "CS_REASON_NO_EVENT"              },  /* 2190 */
        { CS_REASON_INVALID_EVENT,         "CS_REASON_INVALID_EVENT"         },  /* 2191 */
        { CS_REASON_CREATED,               "CS_REASON_CREATED"               },  /* 2192 */
        { CS_REASON_EVENT_WAS_SET,         "CS_REASON_EVENT_WAS_SET"         },  /* 2193 */
        { CS_REASON_EVENT_WAS_CLEAR,       "CS_REASON_EVENT_WAS_CLEAR"       },  /* 0000 */
        { CS_REASON_INSUF_PRIV,            "CS_REASON_INSUF_PRIV"            },  /* 2194 */
        { CS_REASON_INSUF_MEMORY,          "CS_REASON_INSUF_MEMORY"          },  /* 2195 */
        { CS_REASON_NO_CHANNEL,            "CS_REASON_NO_CHANNEL"            },  /* 2196 */
        { CS_REASON_INVALID_CHANNEL,       "CS_REASON_INVALID_CHANNEL"       },  /* 2197 */
        { CS_REASON_UNSUPPORTED_CONFIG,    "CS_REASON_UNSUPPORTED_CONFIG"    },  /* 2198 */
        { CS_REASON_INSUF_ARG,             "CS_REASON_INSUF_ARG"             },  /* 2199 */
        { CS_REASON_BAD_CONFIG_FORMAT,     "CS_REASON_BAD_CONFIG_FORMAT"     },  /* 2200 */
        { CS_REASON_ISR_TABLE_FULL,        "CS_REASON_ISR_TABLE_FULL"        },  /* 2201 */
        { CS_REASON_POLL_FULL,             "CS_REASON_POLL_FULL"             },  /* 2202 */
        { CS_REASON_INVALID_BUFFER,        "CS_REASON_INVALID_BUFFER"        },  /* 2203 */
        { CS_REASON_INVALID_FUNCTION,      "CS_REASON_INVALID_FUNCTION"      },  /* 2204 */
        { CS_REASON_INVALID_PRIORITY,      "CS_REASON_INVALID_PRIORITY"      },  /* 2205 */
        { CS_REASON_NO_DEVICE,             "CS_REASON_NO_DEVICE"             },  /* 2206 */
        { CS_REASON_PARITY,                "CS_REASON_PARITY"                },  /* 2207 */
        { CS_REASON_FRAMING,               "CS_REASON_FRAMING"               },  /* 2208 */
        { CS_REASON_OVERRUN,               "CS_REASON_OVERRUN"               },  /* 2209 */
        { CS_REASON_CHANNEL_NOT_ASSIGNED,  "CS_REASON_CHANNEL_NOT_ASSIGNED"  },  /* 2210 */
        { CS_REASON_INVALID_BIT_NUMBER,    "CS_REASON_INVALID_BIT_NUMBER"    },  /* 2211 */
        { CS_REASON_INVALID_BAUD_RATE,     "CS_REASON_INVALID_BAUD_RATE"     },  /* 2212 */
        { CS_REASON_INVALID_PARITY,        "CS_REASON_INVALID_PARITY"        },  /* 2213 */
        { CS_REASON_INVALID_STOPBITS,      "CS_REASON_INVALID_STOPBITS"      },  /* 2214 */
        { CS_REASON_INVALID_DATABITS,      "CS_REASON_INVALID_DATABITS"      },  /* 2215 */
        { CS_REASON_IO_WAS_CANCELLED,      "CS_REASON_IO_WAS_CANCELLED"      },  /* 2216 */
        { CS_REASON_DUPLICATE_DEVICE,      "CS_REASON_DUPLICATE_DEVICE"      },  /* 2217 */
        { CS_REASON_BAD_STACK_SIZE,        "CS_REASON_BAD_STACK_SIZE"        },  /* 2218 */
        { CS_REASON_UNKNOWN_ROUTINE,       "CS_REASON_UNKNOWN_ROUTINE"       },  /* 2219 */
        { CS_REASON_UNEXPECTED_IOERR,      "CS_REASON_UNEXPECTED_IOERR"      },  /* 2220 */
        { CS_REASON_NO_PROCESS_SLOT,       "CS_REASON_NO_PROCESS_SLOT"       },  /* 2221 */
        { CS_REASON_INVALID_PID,           "CS_REASON_INVALID_PID"           },  /* 2222 */
        { CS_REASON_UNKNOWN_SHMEM,         "CS_REASON_UNKNOWN_SHMEM"         },  /* 2223 */
        { CS_REASON_NO_SUCH_TASK,          "CS_REASON_NO_SUCH_TASK"          },  /* 2224 */
        { CS_REASON_LOCK_FAIL,             "CS_REASON_LOCK_FAIL"             },  /* 2225 */
        { CS_REASON_TIMEOUT,               "CS_REASON_TIMEOUT"               },  /* 2226 */
        { CS_REASON_NOT_QUEUED,            "CS_REASON_NOT_QUEUED"            },  /* 2227 */
        { CS_REASON_FILE_NOT_FOUND,        "CS_REASON_FILE_NOT_FOUND"        },  /* 2228 */
        { CS_REASON_PATH_NOT_FOUND,        "CS_REASON_PATH_NOT_FOUND"        },  /* 2229 */
        { CS_REASON_BAD_NETPATH,           "CS_REASON_BAD_NETPATH"           },  /* 2230 */

        { CS_REASON_NONEXISTENT,           "CS_REASON_NONEXISTENT"           },  /* 2400 */
        { CS_REASON_EOF,                   "CS_REASON_EOF"                   },  /* 2401 */

        { MH_INIT_MISSING_TOKENS,          "MH_INIT_MISSING_TOKENS"          },  /* 3000 */
        { MH_INIT_DUPLICATE_DEST,          "MH_INIT_DUPLICATE_DEST"          },  /* 3001 */
        { MH_INIT_DUPLICATE_DIST,          "MH_INIT_DUPLICATE_DIST"          },  /* 3002 */
        { MH_INIT_DUPLICATE_SHMEM,         "MH_INIT_DUPLICATE_SHMEM"         },  /* 3003 */
        { MH_READ_FAILURE,                 "MH_READ_FAILURE"                 },  /* 3004 */
        { MH_WRITE_FAILURE,                "MH_WRITE_FAILURE"                },  /* 3005 */
        { MH_INIT_ALLOC_ERROR,             "MH_INIT_ALLOC_ERROR"             },  /* 3006 */
        { MH_INIT_CREATE_DIST_FAILED,      "MH_INIT_CREATE_DIST_FAILED"      },  /* 3007 */
        { MH_INIT_CREATE_NOTQUEUE_FAILED,  "MH_INIT_CREATE_NOTQUEUE_FAILED"  },  /* 3008 */
        { MH_INIT_INVALID_TOKEN,           "MH_INIT_INVALID_TOKEN"           },  /* 3009 */
        { MH_INIT_NAME_ERROR,              "MH_INIT_NAME_ERROR"              },  /* 3010 */
        { MH_INIT_NAME_NOT_FOUND,          "MH_INIT_NAME_NOT_FOUND"          },  /* 3011 */
        { MH_INIT_SHR_MEM_ALLOC_FAIL,      "MH_INIT_SHR_MEM_ALLOC_FAIL"      },  /* 3012 */
        { MH_INIT_EMPTY_DIST,              "MH_INIT_EMPTY_DIST"              },  /* 3013 */
        { MH_INIT_NO_CONFIG_INFO,          "MH_INIT_NO_CONFIG_INFO"          },  /* 3014 */
        { MH_PRIORITY_TOO_LOW,             "MH_PRIORITY_TOO_LOW"             },  /* 3015 */
        { MH_INVALID_DESTID,               "MH_INVALID_DESTID"               },  /* 3016 */
        { MH_INVALID_INDEX,                "MH_INVALID_INDEX"                },  /* 3017 */
        { MH_NOT_TASK,                     "MH_NOT_TASK"                     },  /* 3018 */
        { MH_QUEUED_ENTRY_RETURNED,        "MH_QUEUED_ENTRY_RETURNED"        },  /* 3019 */
        { MH_QUEUED_ENTRY_NOT_RETURNED,    "MH_QUEUED_ENTRY_NOT_RETURNED"    },  /* 3020 */
        { MH_QUEUED_EMPTY_FREE_POOL,       "MH_QUEUED_EMPTY_FREE_POOL"       },  /* 3021 */
        { MH_BFR_OFLOW,                    "MH_BFR_OFLOW"                    },  /* 3022 */
        { MH_INIT_PROCESS,                 "MH_INIT_PROCESS"                 },  /* 3023 */
        { MH_DATA_READ,                    "MH_DATA_READ"                    },  /* 3024 */
        { MH_NO_DATA_TO_READ,              "MH_NO_DATA_TO_READ"              },  /* 3025 */
        { MH_UNABLE_ALLOC_MSG,             "MH_UNABLE_ALLOC_MSG"             },  /* 3026 */
        { MH_NETWORK_READ_FAILURE,         "MH_NETWORK_READ_FAILURE"         },  /* 3027 */
        { MH_NETWORK_WRITE_FAILURE,        "MH_NETWORK_WRITE_FAILURE"        },  /* 3028 */
        { MH_NETWORK_OPEN_FAILURE,         "MH_NETWORK_OPEN_FAILURE"         },  /* 3029 */
        { MH_NET_HANDLE_CLONING_FAILURE,   "MH_NET_HANDLE_CLONING_FAILURE"   },  /* 3030 */
        { MH_NETWORK_READ_REPOST,          "MH_NETWORK_READ_REPOST"          },  /* 3031 */
        { MH_NETWORK_WRITE_REPOST,         "MH_NETWORK_WRITE_REPOST"         },  /* 3032 */
        { MH_MESSAGE_TOO_LONG,             "MH_MESSAGE_TOO_LONG"             },  /* 3033 */
        { MH_RETURN_ERROR,                 "MH_RETURN_ERROR"                 },  /* 3034 */
        { MH_NETTALK_DROP_GUARANTEED,      "MH_NETTALK_DROP_GUARANTEED"      },  /* 3035 */
        { MH_TASK_IN_USE,                  "MH_TASK_IN_USE"                  },  /* 3036 */

        { 0xFFFF,                          "unknown"                         }
    } ;

    UWORD           uwReason = REASON( rRetCode ) ;
    UWORD           uwI ;
    CHAR            *sName = NULL ;
    static CHAR     sReason[20] ;

    for ( uwI = 0 ; Names[uwI].uwReason != 0xFFFF ; uwI++ )  {
        if ( uwReason == Names[uwI].uwReason )  {
            sName = Names[uwI].sReasonName ;
            break ;
        } 
    }
    /*
     * reason not found, return the reason number
     */
    if ( sName == NULL ) {
        sprintf( sReason, "%u (0x%04X)", uwReason, uwReason ) ;
        sName = sReason ;
    }
    return( sName ) ;
}
