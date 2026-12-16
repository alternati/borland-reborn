/* opts: -mm -O -Z -p -Y */
/* link: with NAMEPOOL */
/* Role: test of the modding build (tools/modedits.py): a new source file in an overlay,
   NAMEPOOL's, with data of its own.  MOD_OVL_NOTE does what MOD_NOTE does (MODNOTE.C): it
   checks its data and the caller's string (0: none) and ends TCC with exit code 7 if
   anything is wrong. */
extern void far pascal EXIT(int);
static char near ovl_text[]="the overlaid note";    /* a string (_DATA) */
static unsigned int ovl_step=7;                 /* initialised data (_DATA) */
static unsigned int ovl_count,ovl_total;        /* zeroed data (_BSS) */
static unsigned int ovl_largest;

void far pascal MOD_OVL_NOTE(char near *text,unsigned int value)
{
    unsigned int i;

    ++ovl_count;
    ovl_total+=ovl_step;
    if(text)
        for(i=0;i<sizeof(ovl_text);i++)
            if(text[i]!=ovl_text[i]) EXIT(7);
    if(ovl_text[16]!='e' || ovl_total!=ovl_count*7) EXIT(7);
    if(value>ovl_largest) ovl_largest=value;
}
