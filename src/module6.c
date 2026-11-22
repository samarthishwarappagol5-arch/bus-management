#include "../include/models.h"
#include "../include/module6.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <direct.h>
#define make_dir(p) _mkdir(p)
#else
#include <sys/stat.h>
#define make_dir(p) mkdir(p,0700)
#endif
#define ATT_MAX 1000
#define ATT_FILE "data/attendance.dat"
static Attendance records[ATT_MAX]; static size_t used;
static int read_line(const char*p,char*b,size_t n){size_t z;int c;printf("%s",p);if(!fgets(b,(int)n,stdin))return 0;z=strlen(b);if(z&&b[z-1]=='\n')b[z-1]=0;else while((c=getchar())!='\n'&&c!=EOF){}return 1;}
static int load_records(void){FILE*f=fopen(ATT_FILE,"rb");size_t n;if(!f){used=0;return 1;}n=fread(records,sizeof(Attendance),ATT_MAX+1,f);if(ferror(f)||n>ATT_MAX){fclose(f);puts("Attendance file is invalid or too large.");return 0;}used=n;if(fgetc(f)!=EOF){fclose(f);puts("Attendance file contains an incomplete record.");return 0;}fclose(f);return 1;}
static int save_records(void){FILE*f=fopen(ATT_FILE,"wb");if(!f){perror(ATT_FILE);return 0;}if(fwrite(records,sizeof(Attendance),used,f)!=used){perror("write attendance");fclose(f);return 0;}if(fclose(f)){perror("close attendance");return 0;}return 1;}
static int valid_date(const char*s){return strlen(s)==10&&s[4]=='-'&&s[7]=='-';}
static void record_attendance(void){Attendance a,old;size_t i;char status[8];int found=-1;memset(&a,0,sizeof a);if(!read_line("Attendance ID: ",a.attendanceId,sizeof a.attendanceId)||!a.attendanceId[0]||!read_line("Driver ID: ",a.driverId,sizeof a.driverId)||!a.driverId[0]||!read_line("Date (YYYY-MM-DD): ",a.date,sizeof a.date)||!valid_date(a.date)){puts("Enter IDs and date as YYYY-MM-DD.");return;}if(!read_line("Present? (1 yes, 0 no): ",status,sizeof status)||(strcmp(status,"0")&&strcmp(status,"1"))){puts("Enter 1 for present or 0 for absent.");return;}a.status=strcmp(status,"1")==0?PRESENT:ABSENT;for(i=0;i<used;i++)if(!strcmp(records[i].driverId,a.driverId)&&!strcmp(records[i].date,a.date)){found=(int)i;break;}if(found>=0){old=records[found];records[found]=a;}else{if(used>=ATT_MAX){puts("Attendance storage is full.");return;}records[used++]=a;}if(!save_records()){if(found>=0)records[found]=old;else --used;puts("Could not save attendance.");}else puts(found>=0?"Attendance updated.":"Attendance recorded.");}
static void view_attendance(void){size_t i;if(!used){puts("No attendance records.");return;}puts("\nATTENDANCE ID       DRIVER ID           DATE        STATUS");for(i=0;i<used;i++)printf("%-19s %-19s %-11s %s\n",records[i].attendanceId,records[i].driverId,records[i].date,records[i].status==PRESENT?"Present":"Absent");}
void module6Menu(UserRole role){char b[16],*e;long c;if(role!=TRANSPORT_ADMIN&&role!=SUPER_ADMIN){puts("Access denied. Admin role required.");return;}make_dir("data");if(!load_records())return;for(;;){puts("\n--- MODULE 6: DRIVER ATTENDANCE ---\n1 Record/update attendance\n2 View attendance records\n0 Return");if(!read_line("Choice: ",b,sizeof b))return;c=strtol(b,&e,10);if(*e||!*b){puts("Invalid choice.");continue;}switch(c){case 1:record_attendance();break;case 2:view_attendance();break;case 0:return;default:puts("Invalid choice.");}}}
