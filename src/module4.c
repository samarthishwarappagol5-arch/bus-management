#include "../include/models.h"
#include "../include/module4.h"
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
#define MAX_RECORDS 500
#define STOP_FILE "data/stops.dat"
#define ROUTE_FILE "data/routes.dat"
static Stop stops[MAX_RECORDS]; static Route routes[MAX_RECORDS];
static size_t stopCount,routeCount;
static int input(const char *p,char *b,size_t n){size_t k;int c;printf("%s",p);if(!fgets(b,(int)n,stdin))return 0;k=strlen(b);if(k&&b[k-1]=='\n')b[k-1]=0;else while((c=getchar())!='\n'&&c!=EOF){}return 1;}
static int load(const char *p,void *a,size_t sz,size_t *n){FILE*f=fopen(p,"rb");size_t k;if(!f){*n=0;return 1;}k=fread(a,sz,MAX_RECORDS+1,f);if(ferror(f)||k>MAX_RECORDS){fclose(f);printf("Invalid data file: %s\n",p);return 0;}*n=k;if(fgetc(f)!=EOF){fclose(f);printf("Incomplete data file: %s\n",p);return 0;}fclose(f);return 1;}
static int save(const char*p,const void*a,size_t sz,size_t n){FILE*f=fopen(p,"wb");if(!f){perror(p);return 0;}if(fwrite(a,sz,n,f)!=n){perror("write");fclose(f);return 0;}if(fclose(f)){perror("close");return 0;}return 1;}
static int findStop(const char*id){size_t i;for(i=0;i<stopCount;i++)if(!strcmp(stops[i].stopId,id))return(int)i;return-1;}
static int findRoute(const char*id){size_t i;for(i=0;i<routeCount;i++)if(!strcmp(routes[i].routeId,id))return(int)i;return-1;}
static void addStop(void){Stop s;memset(&s,0,sizeof s);if(stopCount>=MAX_RECORDS){puts("Stop storage full.");return;}if(!input("Stop ID: ",s.stopId,sizeof s.stopId)||!s.stopId[0]||findStop(s.stopId)>=0){puts("Empty or duplicate stop ID.");return;}if(!input("Stop name: ",s.stopName,sizeof s.stopName)||!s.stopName[0]){puts("Name required.");return;}stops[stopCount++]=s;if(!save(STOP_FILE,stops,sizeof(Stop),stopCount)){--stopCount;puts("Save failed.");}else puts("Stop saved.");}
static void listStops(void){size_t i;puts("\nSTOP ID             STOP NAME");for(i=0;i<stopCount;i++)printf("%-19s %s\n",stops[i].stopId,stops[i].stopName);if(!stopCount)puts("No stops registered.");}
static void addRoute(void){Route r;char id[MAX_ID],*end;long n;int k,idx;memset(&r,0,sizeof r);if(routeCount>=MAX_RECORDS){puts("Route storage full.");return;}if(!input("Route ID: ",r.routeId,sizeof r.routeId)||!r.routeId[0]||findRoute(r.routeId)>=0){puts("Empty or duplicate route ID.");return;}if(!input("Route name: ",r.routeName,sizeof r.routeName)||!r.routeName[0]){puts("Name required.");return;}if(!stopCount){puts("Add stops before creating a route.");return;}printf("Available stops:\n");listStops();if(!input("Number of stops (1-20): ",id,sizeof id)){return;}n=strtol(id,&end,10);if(*end||n<1||n>MAX_STOPS_PER_ROUTE){puts("Invalid stop count.");return;}r.numberOfStops=(int)n;for(k=0;k<r.numberOfStops;k++){if(!input("Stop ID for this position: ",id,sizeof id)||(idx=findStop(id))<0){puts("Unknown stop; route cancelled.");return;}for(int j=0;j<k;j++)if(!strcmp(r.stopIds[j],id)){puts("Duplicate stop in route.");return;}strcpy(r.stopIds[k],stops[idx].stopId);}r.active=1;routes[routeCount++]=r;if(!save(ROUTE_FILE,routes,sizeof(Route),routeCount)){--routeCount;puts("Save failed.");}else puts("Route saved.");}
static void listRoutes(void){size_t i;int j,idx;puts("\nROUTE ID            NAME                                     STATUS    STOPS");for(i=0;i<routeCount;i++){printf("%-19s %-40s %-9s ",routes[i].routeId,routes[i].routeName,routes[i].active?"Active":"Inactive");for(j=0;j<routes[i].numberOfStops;j++){idx=findStop(routes[i].stopIds[j]);printf("%s%s",j?" -> ":"",idx>=0?stops[idx].stopName:routes[i].stopIds[j]);}putchar('\n');}if(!routeCount)puts("No routes registered.");}
static void deactivateRoute(void){char id[MAX_ID],ans[8];int i,old;if(!input("Route ID: ",id,sizeof id)||(i=findRoute(id))<0){puts("Route not found.");return;}if(!routes[i].active){puts("Already inactive.");return;}if(!input("Confirm deactivation (y/n): ",ans,sizeof ans)|| (ans[0]!='y'&&ans[0]!='Y')){puts("Cancelled.");return;}old=routes[i].active;routes[i].active=0;if(!save(ROUTE_FILE,routes,sizeof(Route),routeCount)){routes[i].active=old;puts("Save failed.");}else puts("Route deactivated.");}
void module4Menu(UserRole role){char b[16],*e;long c;if(role!=TRANSPORT_ADMIN&&role!=SUPER_ADMIN){puts("Access denied. Admin role required.");return;}make_dir("data");if(!load(STOP_FILE,stops,sizeof(Stop),&stopCount)||!load(ROUTE_FILE,routes,sizeof(Route),&routeCount))return;for(;;){puts("\n--- MODULE 4: ROUTE AND STOP MANAGEMENT ---\n1 Add stop\n2 View stops\n3 Create route\n4 View routes\n5 Deactivate route\n0 Return");if(!input("Choice: ",b,sizeof b))return;c=strtol(b,&e,10);if(*e||! *b){puts("Invalid choice.");continue;}switch(c){case 1:addStop();break;case 2:listStops();break;case 3:addRoute();break;case 4:listRoutes();break;case 5:deactivateRoute();break;case 0:return;default:puts("Invalid choice.");}}}

