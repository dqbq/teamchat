#include "date_header.h"

/* Civil calendar from a day count, by era arithmetic: split
   days since 1970-01-01 into 400-year eras (146097 days,
   the exact Gregorian leap cycle), then year-of-era and
   day-of-year, then month/day by the March-based month
   lengths that put the leap day at the era-year end. All
   inputs are non-negative here (the caller range is checked
   first), so plain division is exact. */
int tc_api_date_header(long long epoch_seconds, char *out,
                       size_t cap){
  static const char *const dow[]={
    "Thu","Fri","Sat","Sun","Mon","Tue","Wed"};
  static const char *const mon[]={
    "Jan","Feb","Mar","Apr","May","Jun",
    "Jul","Aug","Sep","Oct","Nov","Dec"};
  /* "Date: " + 29-byte IMF-fixdate + CRLF + NUL. */
  enum { NEED=6+29+2+1 };
  long long days, secs, z, era, doe, yoe, y, doy, mp, d, m;
  int hh, mm, ss, i;
  char tmp[NEED];
  if(!out||cap==0) return 0;
  out[0]=0;
  if(epoch_seconds<0||epoch_seconds>253402300799LL) return 0;
  if(cap<NEED) return 0;
  days=epoch_seconds/86400;
  secs=epoch_seconds%86400;
  hh=(int)(secs/3600); mm=(int)((secs%3600)/60);
  ss=(int)(secs%60);
  /* Shift the epoch to 0000-03-01 so March starts the year. */
  z=days+719468;
  era=z/146097;
  doe=z-era*146097;                       /* [0,146096] */
  yoe=(doe-doe/1460+doe/36524-doe/146096)/365;
  y=yoe+era*400;                          /* March-based year */
  doy=doe-(365*yoe+yoe/4-yoe/100);        /* [0,365] */
  mp=(5*doy+2)/153;                       /* March=0..Feb=11 */
  d=doy-(153*mp+2)/5+1;                   /* [1,31] */
  m=mp<10?mp+3:mp-9;                      /* [1,12] */
  if(m<=2) y+=1;                          /* Jan/Feb: next year */
  /* Fixed-width assembly by hand: no stdio in a module. */
  tmp[0]='D'; tmp[1]='a'; tmp[2]='t'; tmp[3]='e';
  tmp[4]=':'; tmp[5]=' ';
  for(i=0;i<3;i++) tmp[6+i]=dow[days%7][i];
  tmp[9]=','; tmp[10]=' ';
  tmp[11]=(char)('0'+(int)(d/10)); tmp[12]=(char)('0'+(int)(d%10));
  tmp[13]=' ';
  for(i=0;i<3;i++) tmp[14+i]=mon[m-1][i];
  tmp[17]=' ';
  tmp[18]=(char)('0'+(int)(y/1000%10));
  tmp[19]=(char)('0'+(int)(y/100%10));
  tmp[20]=(char)('0'+(int)(y/10%10));
  tmp[21]=(char)('0'+(int)(y%10));
  tmp[22]=' ';
  tmp[23]=(char)('0'+hh/10); tmp[24]=(char)('0'+hh%10);
  tmp[25]=':';
  tmp[26]=(char)('0'+mm/10); tmp[27]=(char)('0'+mm%10);
  tmp[28]=':';
  tmp[29]=(char)('0'+ss/10); tmp[30]=(char)('0'+ss%10);
  tmp[31]=' '; tmp[32]='G'; tmp[33]='M'; tmp[34]='T';
  tmp[35]='\r'; tmp[36]='\n'; tmp[37]=0;
  for(i=0;i<NEED;i++) out[i]=tmp[i];
  return 1;
}
