#include "../include/models.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <conio.h>
#include <direct.h>
#define make_dir(path) _mkdir(path)
#else
#include <sys/stat.h>
#include <termios.h>
#include <unistd.h>
#define make_dir(path) mkdir(path, 0700)
#endif

#define USERS_FILE "data/users.dat"
#define MAX_USERS 1000

static User users[MAX_USERS];
static size_t count;
static int read_line(const char *prompt, char *s, size_t cap) {
    size_t n; int ch;
    fputs(prompt, stdout); fflush(stdout);
    if (!fgets(s, (int)cap, stdin)) return 0;
    n = strlen(s);
    if (n && s[n-1] == '\n') s[n-1] = '\0';
    else while ((ch = getchar()) != '\n' && ch != EOF) { }
    return 1;
}

static int hidden_password(const char *prompt, char *out, size_t cap) {
    size_t n = 0; int c;
    fputs(prompt, stdout); fflush(stdout);
#ifdef _WIN32
    while ((c = _getch()) != '\r' && c != '\n') {
        if (c == 3) return 0;
        if (c == '\b') { if (n) --n; continue; }
        if (c >= 32 && c <= 126 && n + 1 < cap) out[n++] = (char)c;
    }
    putchar('\n');
#else
    {
        struct termios oldt, newt; int echo_off = isatty(STDIN_FILENO) && tcgetattr(STDIN_FILENO, &oldt) == 0;
        if (echo_off) { newt = oldt; newt.c_lflag &= (tcflag_t)~ECHO; tcsetattr(STDIN_FILENO, TCSAFLUSH, &newt); }
        while ((c = getchar()) != EOF && c != '\n') {
            if (c == 127 || c == '\b') { if (n) --n; }
            else if (c >= 32 && c <= 126 && n + 1 < cap) out[n++] = (char)c;
        }
        if (echo_off) { tcsetattr(STDIN_FILENO, TCSAFLUSH, &oldt); putchar('\n'); }
        if (c == EOF) return 0;
    }
#endif
    out[n] = '\0'; return 1;
}

static const char *role_name(UserRole r) {
    switch (r) { case STUDENT:return "Student"; case DRIVER:return "Driver";
        case TRANSPORT_ADMIN:return "Transport Admin"; case SUPER_ADMIN:return "Super Admin"; default:return "Invalid"; }
}
static int valid_role(int r) { return r >= STUDENT && r <= SUPER_ADMIN; }
static int find_user(const char *id) {
    size_t i; for (i=0;i<count;i++) if (!strcmp(users[i].userId,id)) return (int)i; return -1;
}
static int load_users(void) {
    FILE *fp; size_t n;
    make_dir("data");
    fp = fopen(USERS_FILE,"rb");
    if (!fp) { fp=fopen(USERS_FILE,"wb"); if (!fp) { perror(USERS_FILE); return 0; } fclose(fp); count=0; return 1; }
    n=fread(users,sizeof(User),MAX_USERS+1,fp);
    if (ferror(fp) || n>MAX_USERS) { fprintf(stderr,"User file cannot be read or exceeds %d records.\n",MAX_USERS); fclose(fp); return 0; }
    count=n;
    if (fgetc(fp)!=EOF) { fprintf(stderr,"User file has an incomplete or oversized record.\n"); fclose(fp); return 0; }
    fclose(fp); return 1;
}
static int save_users(void) {
    FILE *fp=fopen(USERS_FILE,"wb");
    if (!fp) { perror(USERS_FILE); return 0; }
    if (fwrite(users,sizeof(User),count,fp)!=count) { perror("Writing users.dat"); fclose(fp); return 0; }
    if (fclose(fp)!=0) { perror("Closing users.dat"); return 0; }
    return 1;
}
static int strong_password(const char *p) {
    int upper=0,lower=0,digit=0,special=0; size_t i,n=strlen(p);
    if(n<8 || n>=MAX_PASSWORD) return 0;
    for(i=0;i<n;i++){unsigned char c=(unsigned char)p[i]; if(isupper(c))upper=1; else if(islower(c))lower=1; else if(isdigit(c))digit=1; else special=1;}
    return upper&&lower&&digit&&special;
}
static int choose_role(UserRole *role) {
    char b[16],*end; long v;
    puts("1 Student  2 Driver  3 Transport Admin  4 Super Admin");
  if (!read_line("Role: ", b, sizeof b))
{
    return 0;
}

v = strtol(b, &end, 10);
while (*end == ' ')
{
    end++;
}
    if(!*b||*end||!valid_role((int)v)){puts("Invalid role.");return 0;} *role=(UserRole)v; return 1;
}
static void create_user(void) {
    User u; char p[MAX_PASSWORD],q[MAX_PASSWORD];
    if(count>=MAX_USERS){puts("User file is full.");return;}
    memset(&u,0,sizeof u);
    if(!read_line("User ID: ",u.userId,sizeof u.userId)||!u.userId[0]||
       !read_line("Full name: ",u.name,sizeof u.name)||!u.name[0]||!choose_role(&u.role)) return;
    if(find_user(u.userId)>=0){puts("That user ID already exists.");return;}
    do {
        if(!hidden_password("Password: ",p,sizeof p)||!hidden_password("Confirm password: ",q,sizeof q)){puts("Password entry cancelled.");return;}
        if(strcmp(p,q)){puts("Passwords do not match; try again.");continue;}
        if(!strong_password(p)){puts("Weak password. Use 8-29 characters with uppercase, lowercase, a number, and a special character.");continue;}
        break;
    } while(1);
    strcpy(u.password,p); memset(p,0,sizeof p); memset(q,0,sizeof q);
    u.active=1; u.failedattempts=0; u.locked=0;
    users[count++]=u;
    if(save_users()) puts("User created and saved."); else {--count; puts("Could not save user; operation rolled back in memory.");}
}
static void view_users(void) {
    size_t i;
    puts("\nUSER ID              NAME                                     ROLE                 STATUS");
    for(i=0;i<count;i++) printf("%-20s %-40s %-20s %s\n",users[i].userId,users[i].name,role_name(users[i].role),users[i].active?"Active":"Inactive");
    if(!count) puts("No users found.");
}
static int target_index(char *id) { int i; if(!read_line("User ID: ",id,MAX_ID))return -1; i=find_user(id); if(i<0)puts("User not found."); return i; }
static void update_user(void) {
    char id[MAX_ID],name[MAX_NAME]; UserRole role; int i; User old;
    i=target_index(id); if(i<0)return; old=users[i];
    if(!read_line("New full name: ",name,sizeof name)||!name[0]||!choose_role(&role))return;
    strcpy(users[i].name,name); users[i].role=role;
    if(!save_users()){users[i]=old;puts("Save failed; changes reverted.");}else puts("User updated and saved.");
}
static void deactivate_user(void) {
    char id[MAX_ID],answer[8]; int i; i=target_index(id); if(i<0)return;
    if(!users[i].active){puts("Account is already inactive.");return;}
    if(!read_line("Confirm deactivation? (y/n): ",answer,sizeof answer)|| (answer[0]!='y'&&answer[0]!='Y')){puts("Cancelled.");return;}
    users[i].active=0; if(!save_users()){users[i].active=1;puts("Save failed; status reverted.");}else puts("Account deactivated.");
}
static void change_role(void) {
    char id[MAX_ID]; int i; UserRole role,old;
    i=target_index(id); if(i<0||!choose_role(&role))return; old=users[i].role; users[i].role=role;
    if(!save_users()){users[i].role=old;puts("Save failed; role reverted.");}else printf("Role saved as %s.\n",role_name(role));
}
int main(void) {
    char input[16],*end; long choice;
    if(!load_users())return 1;
    puts("Module 2 - User & Role Management (standalone demonstration)");
    puts("This demo treats the operator as Super Admin. Existing accounts are read from data/users.dat.");
    for(;;){
        puts("\n1. Create User\n2. View All Users\n3. Update User\n4. Deactivate User\n5. Assign / Change Role\n6. Return / Exit");
        if(!read_line("Choice: ",input,sizeof input))break;
        choice=strtol(input,&end,10); while(*end==' ')end++; if(!*input||*end){puts("Enter a menu number.");continue;}
        switch(choice){case 1:create_user();break;case 2:view_users();break;case 3:update_user();break;case 4:deactivate_user();break;case 5:change_role();break;case 6:return 0;default:puts("Invalid choice.");}
    }
    return 0;
}
