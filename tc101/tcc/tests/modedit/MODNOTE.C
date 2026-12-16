/* opts: -mm -G -O -Z -p */
/* link: with RMAIN13C */
/* Role: test of the modding build (tools/modedits.py): a new source file in the resident
   code, joining RMAIN13C's code segment, with data of its own.  MOD_NOTE counts its calls and
   checks that its string, its initialised and its zeroed data hold what they should, and that
   the caller's string (0: none) is the same as its own.  If not, TCC ends with exit code 7;
   else nothing changes, so TCC's output does not either. */
extern void far pascal EXIT(int);
#define NOTE_SUM 1685                           /* the sum of note_text's characters */
static char near *note_text="the resident note";    /* a string and a near pointer to it */
static unsigned int note_step[3]={5,11,23};     /* initialised data (_DATA) */
static unsigned int note_count,note_total;      /* zeroed data (_BSS) */
static unsigned int note_last;

void far pascal MOD_NOTE(char near *text,unsigned int value)
{
    unsigned int i,sum;

    ++note_count;
    note_total+=note_step[0]+note_step[1]+note_step[2];
    for(sum=i=0;note_text[i];i++) {
        sum+=note_text[i];
        if(text && text[i]!=note_text[i]) EXIT(7);
    }
    if(sum!=NOTE_SUM || note_total!=note_count*39) EXIT(7);
    note_last=value;
}
