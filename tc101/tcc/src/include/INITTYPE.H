#ifndef INITTYPE_H
#define INITTYPE_H
#include "RTL.H"
#include "DATA.H"
#include "OVL.H"
#include "STRUCTS.H"


extern unsigned int far pascal POOL_INIT(unsigned int far *,unsigned int);



extern unsigned int SCOPE_POOL_SEG;
extern unsigned char OPTION_BLOCK; /* DS:167E */
extern unsigned char OPTION_MEMORY_MODEL; /* DS:167F */
extern unsigned char NEAR_HELPER_CALLS; /* DS:1681 */
extern unsigned char LANGUAGE_MODE; /* DS:1685 */
extern unsigned char UNSIGNED_CHAR; /* DS:1686 */
extern unsigned char OPTION_CALLING_CONVENTION; /* DS:1695 */
extern unsigned char OPTION_UNDERSCORES; /* DS:16A6 */
extern unsigned char OPTION_FLAGS; /* DS:16F2 */
extern unsigned char OPTION_ENUMS_AS_INT; /* DS:16F4 */
extern unsigned int DEFAULT_CALL_CONVENTION; /* DS:6072 */
extern unsigned int FUNCTION_BODY_DEPTH; /* DS:6076 */
extern unsigned int BCC_TREE_SPECIAL; /* DS:5CDA */
extern unsigned int LOOP_CONTEXT; /* DS:5CFC */
extern unsigned int DIAG_NAME_BUFFER; /* DS:5ACA */
extern unsigned int TOKEN_RECORD_STREAM; /* DS:5D36 */
extern unsigned int TOKEN_STREAM_POS; /* DS:5D48 */
extern unsigned int REPLAY_STREAM_1; /* DS:5FE8 */
extern unsigned int FUNCTION_NAME_TEXT; /* DS:62AA */
extern unsigned char MODEL_FAR_CODE; /* DS:7303 */
extern unsigned int NAME_POOL_SEG; /* DS:735E */

extern unsigned int near C9_TYPE_GRID[2][2][13];
extern unsigned int far *BCC_TYPE_PTR;
extern struct C9Token PSEUDO_REGISTER_TABLE[];
extern struct C9Intrinsic INTRINSIC_TABLE[];
extern struct C9TokenName C9_TOKEN_NAMES[];
extern struct C9TokenName far *C9_TOKEN_END;
extern void (far pascal *SET_SYMBOL_SEGMENT_HOOK)(unsigned int,unsigned int);
extern void (far pascal *SET_SYMBOL_OFFSET_HOOK)(unsigned int,unsigned int);
extern void (far pascal *BEGIN_BACKEND_OUTPUT_HOOK)(void);

#endif
