#include "../include/models.h"
#include "../include/module5.h"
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
#define LIMIT 500
static Trip trips[LIMIT]; static StudentAllocation allocations[LIMIT]; static size_t nt,na;
static int rd(const char*p,char*b,size_t n){size_t z;int c;printf("%s",p);if(!fgets(b,(int)n,stdin))return 0;z=strlen(b);if(z&&b[z-1]=='\n')b[z-1]=0;else while((c=getchar())!='\n'&&c!=EOF){}return 1;}
static int load(const char*p,void*a,size_t z,size_t*n){FILE*f=fopen(p,"rb");size_t k;if(!f){*n=0;return 1;}k=fread(a,z,LIMIT+1,f);if(ferror(f)||k>LIMIT){fclose(f);printf("Invalid data file: %s\n",p);return 0;}*n=k;if(fgetc(f)!=EOF){fclose(f);printf("Incomplete data file: %s\n",p);return 0;}fclose(f);return 1;}
static int save(const char*p,const void*a,size_t z,size_t n){FILE*f=fopen(p,"wb");if(!f){perror(p);return 0;}if(fwrite(a,z,n,f)!=n){perror("write");fclose(f);return 0;}if(fclose(f)){perror("close");return 0;}return 1;}
static int id_used_trip(const char*s){size_t i;for(i=0;i<nt;i++)if(!strcmp(trips[i].tripId,s))return 1;return 0;}
static int id_used_alloc(const char*s){size_t i;for(i=0;i<na;i++)if(!strcmp(allocations[i].allocationId,s))return 1;return 0;}
static int read_status(TripStatus*s){char b[12],*e;long n;if(!rd("Status (1 Scheduled, 2 On route, 3 Delayed, 4 Arrived): ",b,sizeof b))return 0;n=strtol(b,&e,10);if(*e||n<SCHEDULED||n>ARRIVED)return 0;*s=(TripStatus)n;return 1;}
static const char*status_name(TripStatus s){switch(s){case SCHEDULED:return"Scheduled";case ON_ROUTE:return"On route";case DELAYED:return"Delayed";case ARRIVED:return"Arrived";default:return"Unknown";}}
static void add_trip(void){Trip t;memset(&t,0,sizeof t);if(nt>=LIMIT){puts("Trip storage full.");return;}if(!rd("Trip ID: ",t.tripId,sizeof t.tripId)||!t.tripId[0]||id_used_trip(t.tripId)){puts("Trip ID empty or duplicate.");return;}if(!rd("Bus ID: ",t.busId,sizeof t.busId)||!t.busId[0]||!rd("Driver ID: ",t.driverId,sizeof t.driverId)||!t.driverId[0]||!rd("Route ID: ",t.routeId,sizeof t.routeId)||!t.routeId[0]||!rd("Date (YYYY-MM-DD): ",t.date,sizeof t.date)||!rd("Time (HH:MM): ",t.time,sizeof t.time)){puts("Invalid input.");return;}t.status=SCHEDULED;trips[nt++]=t;if(!save("data/trips.dat",trips,sizeof t,nt)){--nt;puts("Save failed.");}else puts("Trip scheduled and saved.");}
static void list_trips(void){size_t i;puts("\nTRIP ID  BUS ID  DRIVER ID  ROUTE ID  DATE  TIME  STATUS");for(i=0;i<nt;i++)printf("%s  %s  %s  %s  %s  %s  %s\n",trips[i].tripId,trips[i].busId,trips[i].driverId,trips[i].routeId,trips[i].date,trips[i].time,status_name(trips[i].status));if(!nt)puts("No trips.");}
static void update_trip(void){char id[MAX_ID];size_t i;TripStatus old;if(!rd("Trip ID: ",id,sizeof id))return;for(i=0;i<nt&&strcmp(id,trips[i].tripId);i++){}if(i==nt){puts("Trip not found.");return;}if(!read_status(&trips[i].status)){puts("Invalid status.");return;}old=trips[i].status;if(!save("data/trips.dat",trips,sizeof(Trip),nt)){trips[i].status=old;puts("Save failed.");}else puts("Trip status saved.");}
static void add_allocation(void){StudentAllocation a;size_t i;memset(&a,0,sizeof a);if(na>=LIMIT){puts("Allocation storage full.");return;}if(!rd("Allocation ID: ",a.allocationId,sizeof a.allocationId)||!a.allocationId[0]||id_used_alloc(a.allocationId)){puts("Allocation ID empty or duplicate.");return;}if(!rd("Student ID: ",a.studentId,sizeof a.studentId)||!a.studentId[0]||!rd("Bus ID: ",a.busId,sizeof a.busId)||!a.busId[0]||!rd("Route ID: ",a.routeId,sizeof a.routeId)||!a.routeId[0]||!rd("Stop ID: ",a.stopId,sizeof a.stopId)||!a.stopId[0]){puts("All IDs are required.");return;}for(i=0;i<na;i++)if(allocations[i].active&&!strcmp(allocations[i].studentId,a.studentId)){puts("Student already has an active allocation.");return;}a.active=1;allocations[na++]=a;if(!save("data/allocations.dat",allocations,sizeof a,na)){--na;puts("Save failed.");}else puts("Student bus allocation saved.");}
static void list_allocations(void){size_t i;puts("\nALLOC ID  STUDENT  BUS  ROUTE  STOP  STATUS");for(i=0;i<na;i++)printf("%s  %s  %s  %s  %s  %s\n",allocations[i].allocationId,allocations[i].studentId,allocations[i].busId,allocations[i].routeId,allocations[i].stopId,allocations[i].active?"Active":"Inactive");if(!na)puts("No allocations.");}
static void cancel_allocation(void){char id[MAX_ID];size_t i;int old;if(!rd("Allocation ID: ",id,sizeof id))return;for(i=0;i<na&&strcmp(id,allocations[i].allocationId);i++){}if(i==na){puts("Allocation not found.");return;}old=allocations[i].active;allocations[i].active=0;if(!save("data/allocations.dat",allocations,sizeof(StudentAllocation),na)){allocations[i].active=old;puts("Save failed.");}else puts("Allocation deactivated.");}
void module5Menu(UserRole role){char b[16],*e;long c;if(role!=TRANSPORT_ADMIN&&role!=SUPER_ADMIN){puts("Access denied. Admin role required.");return;}make_dir("data");if(!load("data/trips.dat",trips,sizeof(Trip),&nt)||!load("data/allocations.dat",allocations,sizeof(StudentAllocation),&na))return;for(;;){puts("\n--- MODULE 5: TRIP AND BUS ALLOCATION ---\n1 Schedule trip\n2 View trips\n3 Update trip status\n4 Allocate bus/route/stop to student\n5 View student allocations\n6 Deactivate student allocation\n0 Return");if(!rd("Choice: ",b,sizeof b))return;c=strtol(b,&e,10);if(*e||!*b){puts("Invalid choice.");continue;}switch(c){case 1:add_trip();break;case 2:list_trips();break;case 3:update_trip();break;case 4:add_allocation();break;case 5:list_allocations();break;case 6:cancel_allocation();break;case 0:return;default:puts("Invalid choice.");}}}

