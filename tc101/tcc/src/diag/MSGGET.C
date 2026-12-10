/* target: seg004_MSGGET */
/* opts: -mm -G- -O -Z -r- -p -a */
/* Role: diagnostics: returns the text of a message number from BCC's message table, loading
   its overlay image first. Map of all sources: docs/SOURCE-MAP.md. */
/* Overview: BCC's message texts are not in the data segment. They live in a separate
   loadable image (MESSAGES.C, described by BCC_MESSAGE_IMAGE) that the overlay
   manager brings into memory on demand: OVR_ENSURE_IMAGE_LOADED (overlay/OVRLOAD.ASM)
   loads it if needed and returns a far pointer to its start. The image starts with a
   table of word offsets, one per message number, so the text of message index is at
   segment of the image : table[index]. Called only by BCC_FORMAT_DIAGNOSTIC
   (DIAGFMT.C), which is built in the same object. */
#include <dos.h>
extern unsigned char far BCC_MESSAGE_IMAGE[];
extern unsigned int far * far pascal OVR_ENSURE_IMAGE_LOADED(void far *);
/* Returns a far pointer to the printf format text of message number index. The
   pointer is valid while the image stays loaded; the caller uses it at once. */
static char far * far pascal BCC_MESSAGE_TEXT(unsigned int index)
{
    unsigned int far *table;
    table=OVR_ENSURE_IMAGE_LOADED(BCC_MESSAGE_IMAGE);
    /* 1.01: the segment is not loaded back from table: DX still holds it from
       OVR_ENSURE_IMAGE_LOADED (no mov dx,[bp-2]; the code ends with mov ax,[es:bx]).
       Neither bc20's ((unsigned long)FP_SEG(table)<<16)|table[index] nor
       MK_FP(FP_SEG(table),table[index]) gives that under TCC 1.01 (both reload DX);
       the pseudo-register read does. */
    return (char far *)MK_FP(_DX,table[index]);
}
