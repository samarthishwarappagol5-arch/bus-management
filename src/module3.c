/*
 * Module 3: Driver and Bus Management (standalone console demo)
 * Place at src/module3.c beside include/models.h.
 * Build from project root:
 *   gcc -std=c11 -Wall -Wextra -pedantic -Iinclude src/module3.c -o module3.exe
 * Runtime data is stored in data/drivers.dat and data/buses.dat.
 */
#include "../include/models.h"
#include "../include/module3.h"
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
#define DRIVER_FILE "data/drivers.dat"
#define BUS_FILE "data/buses.dat"

static Driver drivers[MAX_RECORDS];
static Bus buses[MAX_RECORDS];
static size_t driver_count, bus_count;

static int line(const char *prompt, char *out, size_t cap) {
    size_t n; int ch;
    printf("%s",prompt);
    if(!fgets(out,(int)cap,stdin)) return 0;
    n=strlen(out);
    if(n && out[n-1]=='\n') out[n-1]='\0';
    else while((ch=getchar())!='\n' && ch!=EOF) { }
    return 1;
}
static int load_records(const char *path, void *array, size_t item_size, size_t *count) {
    FILE *f; size_t n;
    f=fopen(path,"rb");
    if(!f){*count=0; return 1;}
    n=fread(array,item_size,MAX_RECORDS+1,f);
    if(ferror(f)||n>MAX_RECORDS){fclose(f);printf("Invalid or oversized data file: %s\n",path);return 0;}
    *count=n;
    if(fgetc(f)!=EOF){fclose(f);printf("Incomplete record in %s\n",path);return 0;}
    fclose(f);return 1;
}
static int save_records(const char *path,const void *array,size_t item_size,size_t count){
    FILE *f=fopen(path,"wb");
    if(!f){perror(path);return 0;}
    if(fwrite(array,item_size,count,f)!=count){perror("write");fclose(f);return 0;}
    if(fclose(f)!=0){perror("close");return 0;} return 1;
}
static int find_driver(const char *id){size_t i;for(i=0;i<driver_count;i++)if(!strcmp(drivers[i].driverId,id))return(int)i;return-1;}
static int find_bus(const char *id){size_t i;for(i=0;i<bus_count;i++)if(!strcmp(buses[i].busId,id))return(int)i;return-1;}
static int driver_user_exists(const char *id){size_t i;for(i=0;i<driver_count;i++)if(!strcmp(drivers[i].userId,id))return 1;return 0;}
static int reg_exists(const char *reg){size_t i;for(i=0;i<bus_count;i++)if(!strcmp(buses[i].registrationNo,reg))return 1;return 0;}
static int read_positive_int(const char *prompt,int *value){char b[32],*end;long n;if(!line(prompt,b,sizeof b))return 0;n=strtol(b,&end,10);while(*end==' ')end++;if(!*b||*end||n<=0||n>10000)return 0;*value=(int)n;return 1;}

static void add_driver(void){Driver d;memset(&d,0,sizeof d);
    if(driver_count>=MAX_RECORDS){puts("Driver storage is full.");return;}
    if(!line("Driver ID: ",d.driverId,sizeof d.driverId)||!d.driverId[0]||find_driver(d.driverId)>=0){puts("Empty or duplicate driver ID.");return;}
    if(!line("Linked User ID: ",d.userId,sizeof d.userId)||!d.userId[0]||driver_user_exists(d.userId)){puts("Empty or already linked user ID.");return;}
    if(!line("License number: ",d.licenseNo,sizeof d.licenseNo)||!d.licenseNo[0]){puts("License number is required.");return;}
    if(!line("Phone: ",d.phone,sizeof d.phone)||!d.phone[0]){puts("Phone is required.");return;}
    d.active=1;drivers[driver_count++]=d;
    if(!save_records(DRIVER_FILE,drivers,sizeof(Driver),driver_count)){--driver_count;puts("Could not save driver.");}else puts("Driver added and saved.");
}
static void list_drivers(void){size_t i;puts("\nDRIVER ID           USER ID             LICENSE                 PHONE          STATUS");
    for(i=0;i<driver_count;i++)printf("%-19s %-19s %-23s %-14s %s\n",drivers[i].driverId,drivers[i].userId,drivers[i].licenseNo,drivers[i].phone,drivers[i].active?"Active":"Inactive");
    if(!driver_count)puts("No drivers registered.");
}
static void set_driver_status(void){char id[MAX_ID],ans[8];int i,old;
    if(!line("Driver ID: ",id,sizeof id)||(i=find_driver(id))<0){puts("Driver not found.");return;}
    if(!line("Set active? (1 yes, 0 no): ",ans,sizeof ans)||(strcmp(ans,"0")&&strcmp(ans,"1"))){puts("Enter 1 or 0.");return;}
    old=drivers[i].active;drivers[i].active=ans[0]=='1';
    if(!save_records(DRIVER_FILE,drivers,sizeof(Driver),driver_count)){drivers[i].active=old;puts("Save failed; reverted.");}else puts("Driver status saved.");
}
static void add_bus(void){Bus b;memset(&b,0,sizeof b);
    if(bus_count>=MAX_RECORDS){puts("Bus storage is full.");return;}
    if(!line("Bus ID: ",b.busId,sizeof b.busId)||!b.busId[0]||find_bus(b.busId)>=0){puts("Empty or duplicate bus ID.");return;}
    if(!line("Registration number: ",b.registrationNo,sizeof b.registrationNo)||!b.registrationNo[0]||reg_exists(b.registrationNo)){puts("Empty or duplicate registration number.");return;}
    if(!read_positive_int("Capacity: ",&b.capacity)){puts("Capacity must be a positive number.");return;}
    b.active=1;buses[bus_count++]=b;
    if(!save_records(BUS_FILE,buses,sizeof(Bus),bus_count)){--bus_count;puts("Could not save bus.");}else puts("Bus added and saved.");
}
static void list_buses(void){size_t i;puts("\nBUS ID              REGISTRATION        CAPACITY   STATUS");
    for(i=0;i<bus_count;i++)printf("%-19s %-19s %-10d %s\n",buses[i].busId,buses[i].registrationNo,buses[i].capacity,buses[i].active?"Active":"Inactive");
    if(!bus_count)puts("No buses registered.");
}
static void set_bus_status(void){char id[MAX_ID],ans[8];int i,old;
    if(!line("Bus ID: ",id,sizeof id)||(i=find_bus(id))<0){puts("Bus not found.");return;}
    if(!line("Set active? (1 yes, 0 no): ",ans,sizeof ans)||(strcmp(ans,"0")&&strcmp(ans,"1"))){puts("Enter 1 or 0.");return;}
    old=buses[i].active;buses[i].active=ans[0]=='1';
    if(!save_records(BUS_FILE,buses,sizeof(Bus),bus_count)){buses[i].active=old;puts("Save failed; reverted.");}else puts("Bus status saved.");
}
static void update_bus_capacity(void){char id[MAX_ID];int i,old,capacity;
    if(!line("Bus ID: ",id,sizeof id)||(i=find_bus(id))<0){puts("Bus not found.");return;}
    if(!read_positive_int("New capacity: ",&capacity)){puts("Capacity must be positive.");return;}
    old=buses[i].capacity;buses[i].capacity=capacity;
    if(!save_records(BUS_FILE,buses,sizeof(Bus),bus_count)){buses[i].capacity=old;puts("Save failed; reverted.");}else puts("Capacity updated.");
}
void module3Menu(UserRole actorRole){char choice[16],*end;long n;
    if(actorRole!=TRANSPORT_ADMIN && actorRole!=SUPER_ADMIN){puts("Access denied. Administrator role required.");return;}
    make_dir("data");
    if(!load_records(DRIVER_FILE,drivers,sizeof(Driver),&driver_count)||!load_records(BUS_FILE,buses,sizeof(Bus),&bus_count))return;
    puts("========== MODULE 3: DRIVER AND BUS MANAGEMENT ==========");
    for(;;){puts("\n1 Add driver\n2 View drivers\n3 Activate/deactivate driver\n4 Add bus\n5 View buses\n6 Activate/deactivate bus\n7 Update bus capacity\n0 Return to main menu");
        if(!line("Choice: ",choice,sizeof choice))return;
        n=strtol(choice,&end,10);while(*end==' ')end++;if(!*choice||*end){puts("Enter a menu number.");continue;}
        switch(n){case 1:add_driver();break;case 2:list_drivers();break;case 3:set_driver_status();break;case 4:add_bus();break;case 5:list_buses();break;case 6:set_bus_status();break;case 7:update_bus_capacity();break;case 0:return;default:puts("Invalid choice.");}
    }
}


