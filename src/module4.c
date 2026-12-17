#include "../include/models.h"
#include "../include/module4.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <direct.h>
#define make_dir(path) _mkdir(path)
#else
#include <sys/stat.h>
#define make_dir(path) mkdir(path, 0700)
#endif

#define MAX_RECORDS 500
#define MAX_ROUTE_TIMES (MAX_RECORDS * MAX_STOPS_PER_ROUTE)
#define STOP_FILE "data/stops.dat"
#define ROUTE_FILE "data/routes.dat"
#define ROUTE_TIMES_FILE "data/route_times.dat"

typedef struct
{
    char routeId[MAX_ID];
    char fromStopId[MAX_ID];
    char toStopId[MAX_ID];
    int minutes;
} RouteStopDuration;

static Stop stops[MAX_RECORDS];
static Route routes[MAX_RECORDS];
static RouteStopDuration routeTimes[MAX_ROUTE_TIMES];
static size_t stopCount, routeCount, routeTimeCount;

static int input(const char *prompt, char *buffer, size_t size)
{
    size_t n;
    int ch;
    printf("%s", prompt);
    if (!fgets(buffer, (int)size, stdin)) return 0;
    n = strlen(buffer);
    if (n && buffer[n - 1] == '\n') buffer[n - 1] = '\0';
    else while ((ch = getchar()) != '\n' && ch != EOF) { }
    return 1;
}

static int readMinutes(const char *prompt, int *minutes)
{
    char buffer[32], *end;
    long value;
    if (!input(prompt, buffer, sizeof buffer)) return 0;
    value = strtol(buffer, &end, 10);
    while (*end == ' ' || *end == '\t' || *end == '\r') ++end;
    if (end == buffer || *end || value < 1 || value > 1440)
    {
        puts("Enter a whole number of minutes from 1 to 1440.");
        return 0;
    }
    *minutes = (int)value;
    return 1;
}

static int loadRecords(const char *path, void *records, size_t recordSize, size_t *count)
{
    FILE *fp = fopen(path, "rb");
    size_t n = 0;
    if (!fp) { *count = 0; return 1; }
    while (n < MAX_RECORDS && fread((char *)records + n * recordSize, recordSize, 1, fp) == 1)
        ++n;
    if (ferror(fp) || (n == MAX_RECORDS && fgetc(fp) != EOF))
    {
        fclose(fp);
        printf("Invalid or oversized data file: %s\n", path);
        return 0;
    }
    if (!feof(fp) && fgetc(fp) != EOF)
    {
        fclose(fp);
        printf("Incomplete data file: %s\n", path);
        return 0;
    }
    fclose(fp);
    *count = n;
    return 1;
}

static int loadRouteTimes(void)
{
    FILE *fp = fopen(ROUTE_TIMES_FILE, "rb");
    size_t n = 0;
    if (!fp) { routeTimeCount = 0; return 1; }
    while (n < MAX_ROUTE_TIMES && fread(&routeTimes[n], sizeof routeTimes[n], 1, fp) == 1)
        ++n;
    if (ferror(fp) || (n == MAX_ROUTE_TIMES && fgetc(fp) != EOF))
    {
        fclose(fp);
        puts("Route travel-time data is invalid or exceeds storage capacity.");
        return 0;
    }
    if (!feof(fp) && fgetc(fp) != EOF)
    {
        fclose(fp);
        puts("Route travel-time data contains an incomplete record.");
        return 0;
    }
    fclose(fp);
    routeTimeCount = n;
    return 1;
}

static int saveRecords(const char *path, const void *records, size_t recordSize, size_t count)
{
    FILE *fp = fopen(path, "wb");
    if (!fp) { perror(path); return 0; }
    if (fwrite(records, recordSize, count, fp) != count)
    {
        perror("write");
        fclose(fp);
        return 0;
    }
    if (fclose(fp) != 0) { perror("close"); return 0; }
    return 1;
}

static int findStop(const char *id)
{
    size_t i;
    for (i = 0; i < stopCount; ++i)
        if (!strcmp(stops[i].stopId, id)) return (int)i;
    return -1;
}

static int findRoute(const char *id)
{
    size_t i;
    for (i = 0; i < routeCount; ++i)
        if (!strcmp(routes[i].routeId, id)) return (int)i;
    return -1;
}

static const char *stopDisplay(const char *id)
{
    int index = findStop(id);
    return index >= 0 ? stops[index].stopName : id;
}

static int findDuration(const char *routeId, const char *from, const char *to)
{
    size_t i;
    for (i = 0; i < routeTimeCount; ++i)
        if (!strcmp(routeTimes[i].routeId, routeId) &&
            !strcmp(routeTimes[i].fromStopId, from) &&
            !strcmp(routeTimes[i].toStopId, to))
            return routeTimes[i].minutes;
    return -1;
}

static void addStop(void)
{
    Stop stop;
    memset(&stop, 0, sizeof stop);
    if (stopCount >= MAX_RECORDS) { puts("Stop storage full."); return; }
    if (!input("Stop ID: ", stop.stopId, sizeof stop.stopId) || !stop.stopId[0] ||
        findStop(stop.stopId) >= 0)
    { puts("Empty or duplicate stop ID."); return; }
    if (!input("Stop name: ", stop.stopName, sizeof stop.stopName) || !stop.stopName[0])
    { puts("Name required."); return; }
    stops[stopCount++] = stop;
    if (!saveRecords(STOP_FILE, stops, sizeof(Stop), stopCount))
    { --stopCount; puts("Save failed."); }
    else puts("Stop saved.");
}

static void listStops(void)
{
    size_t i;
    puts("\n-------------------- REGISTERED STOPS --------------------");
    if (!stopCount) { puts("No stops registered."); return; }
    for (i = 0; i < stopCount; ++i)
        printf("%-20s %s\n", stops[i].stopId, stops[i].stopName);
}

static void listRoutes(void)
{
    size_t i;
    puts("\n======================== ROUTES ========================");
    if (!routeCount) { puts("No routes registered."); return; }

    for (i = 0; i < routeCount; ++i)
    {
        Route *route = &routes[i];
        int j, complete = 1, totalMinutes = 0;
        int stopTotal = route->numberOfStops;
        if (stopTotal < 0) stopTotal = 0;
        if (stopTotal > MAX_STOPS_PER_ROUTE) stopTotal = MAX_STOPS_PER_ROUTE;
        printf("\n----------------------------------------------------------\n");
        printf("Route: %s | %s | %s\n", route->routeId, route->routeName,
               route->active ? "Active" : "Inactive");
        if (stopTotal == 0)
        {
            puts("Source: not set\nDestination: not set\nStops: none");
            continue;
        }
        printf("Source      : %s\n", stopDisplay(route->stopIds[0]));
        if (stopTotal == 1)
        {
            puts("Destination : not set (route has only one stop)");
            printf("Stops and travel time to the next stop:\n  1. %s\n", stopDisplay(route->stopIds[0]));
            puts("Whole trip time: unavailable until a destination stop is added");
            continue;
        }
        printf("Destination : %s\n", stopDisplay(route->stopIds[stopTotal - 1]));
        puts("Stops and travel time to the next stop:");
        for (j = 0; j < stopTotal; ++j)
        {
            printf("  %d. %s", j + 1, stopDisplay(route->stopIds[j]));
            if (j < stopTotal - 1)
            {
                int minutes = findDuration(route->routeId, route->stopIds[j], route->stopIds[j + 1]);
                if (minutes < 0)
                {
                    puts("\n     Time to next stop: not set");
                    complete = 0;
                }
                else
                {
                    printf("\n     Time to next stop: %d min\n", minutes);
                    totalMinutes += minutes;
                }
            }
            else putchar('\n');
        }
        if (complete)
            printf("Whole trip time: %d hr %02d min\n", totalMinutes / 60, totalMinutes % 60);
        else
            puts("Whole trip time: incomplete (set all stop-to-stop times)");
    }
}

static void addRoute(void)
{
    Route route;
    char buffer[MAX_ID], *end;
    long number;
    int i, index;
    memset(&route, 0, sizeof route);
    if (routeCount >= MAX_RECORDS) { puts("Route storage full."); return; }
    if (!input("Route ID: ", route.routeId, sizeof route.routeId) || !route.routeId[0] ||
        findRoute(route.routeId) >= 0)
    { puts("Empty or duplicate route ID."); return; }
    if (!input("Route name: ", route.routeName, sizeof route.routeName) || !route.routeName[0])
    { puts("Name required."); return; }
    if (!stopCount) { puts("Add stops before creating a route."); return; }
    puts("Available stops:");
    listStops();
    if (!input("Number of stops (2-20): ", buffer, sizeof buffer)) return;
    number = strtol(buffer, &end, 10);
    if (*end || number < 2 || number > MAX_STOPS_PER_ROUTE)
    { puts("A route needs 2 to 20 stops so it has a source and destination."); return; }
    route.numberOfStops = (int)number;
    for (i = 0; i < route.numberOfStops; ++i)
    {
        if (!input("Stop ID for this position: ", buffer, sizeof buffer) ||
            (index = findStop(buffer)) < 0)
        { puts("Unknown stop; route cancelled."); return; }
        {
            int j;
            for (j = 0; j < i; ++j)
                if (!strcmp(route.stopIds[j], buffer))
                { puts("Duplicate stop in route."); return; }
        }
        strcpy(route.stopIds[i], stops[index].stopId);
    }
    route.active = 1;
    routes[routeCount++] = route;
    if (!saveRecords(ROUTE_FILE, routes, sizeof(Route), routeCount))
    { --routeCount; puts("Save failed."); return; }
    printf("Route saved. Source: %s | Destination: %s\n",
           stopDisplay(route.stopIds[0]), stopDisplay(route.stopIds[route.numberOfStops - 1]));
    puts("Use option 6 to enter travel time for each leg of this route.");
}

static void setRouteTimes(void)
{
    char routeId[MAX_ID];
    int routeIndex, i, newCount = 0, oldCount = 0;
    RouteStopDuration newValues[MAX_STOPS_PER_ROUTE - 1];
    RouteStopDuration oldValues[MAX_STOPS_PER_ROUTE - 1];
    size_t pos, kept = 0;
    Route *route;

    if (!input("Route ID to time: ", routeId, sizeof routeId) ||
        (routeIndex = findRoute(routeId)) < 0)
    { puts("Route not found."); return; }
    route = &routes[routeIndex];
    if (route->numberOfStops < 2 || route->numberOfStops > MAX_STOPS_PER_ROUTE)
    { puts("This route needs at least two valid stops before travel times can be set."); return; }

    puts("Enter travel time in minutes for each consecutive stop pair.");
    for (i = 0; i < route->numberOfStops - 1; ++i)
    {
        char prompt[2 * MAX_NAME + 96];
        int existing = findDuration(route->routeId, route->stopIds[i], route->stopIds[i + 1]);
        snprintf(prompt, sizeof prompt, "%s to %s, minutes%s: ",
                 stopDisplay(route->stopIds[i]), stopDisplay(route->stopIds[i + 1]),
                 existing >= 0 ? " (replace existing time)" : "");
        if (!readMinutes(prompt, &newValues[newCount].minutes)) return;
        strcpy(newValues[newCount].routeId, route->routeId);
        strcpy(newValues[newCount].fromStopId, route->stopIds[i]);
        strcpy(newValues[newCount].toStopId, route->stopIds[i + 1]);
        newCount++;
    }

    for (pos = 0; pos < routeTimeCount; ++pos)
        if (!strcmp(routeTimes[pos].routeId, route->routeId))
        {
            if (oldCount < MAX_STOPS_PER_ROUTE - 1) oldValues[oldCount++] = routeTimes[pos];
        }

    for (pos = 0; pos < routeTimeCount; ++pos)
        if (strcmp(routeTimes[pos].routeId, route->routeId))
            routeTimes[kept++] = routeTimes[pos];
    routeTimeCount = kept;
    if (routeTimeCount + (size_t)newCount > MAX_ROUTE_TIMES)
    {
        puts("Travel-time storage is full.");
        return;
    }
    for (i = 0; i < newCount; ++i) routeTimes[routeTimeCount++] = newValues[i];
    if (!saveRecords(ROUTE_TIMES_FILE, routeTimes, sizeof(RouteStopDuration), routeTimeCount))
    {
        routeTimeCount = kept;
        for (i = 0; i < oldCount; ++i) routeTimes[routeTimeCount++] = oldValues[i];
        saveRecords(ROUTE_TIMES_FILE, routeTimes, sizeof(RouteStopDuration), routeTimeCount);
        puts("Could not save route times; previous times restored.");
        return;
    }
    printf("Saved %d stop-to-stop times. Whole trip: ", newCount);
    {
        int total = 0;
        for (i = 0; i < newCount; ++i) total += newValues[i].minutes;
        printf("%d hr %02d min\n", total / 60, total % 60);
    }
}

static void deactivateRoute(void)
{
    char id[MAX_ID], answer[8];
    int index, old;
    if (!input("Route ID: ", id, sizeof id) || (index = findRoute(id)) < 0)
    { puts("Route not found."); return; }
    if (!routes[index].active) { puts("Already inactive."); return; }
    if (!input("Confirm deactivation (y/n): ", answer, sizeof answer) ||
        (answer[0] != 'y' && answer[0] != 'Y'))
    { puts("Cancelled."); return; }
    old = routes[index].active;
    routes[index].active = 0;
    if (!saveRecords(ROUTE_FILE, routes, sizeof(Route), routeCount))
    { routes[index].active = old; puts("Save failed."); }
    else puts("Route deactivated.");
}

void module4Menu(UserRole role)
{
    char buffer[16], *end;
    long choice;
    if (role != TRANSPORT_ADMIN && role != SUPER_ADMIN)
    { puts("Access denied. Admin role required."); return; }
    make_dir("data");
    if (!loadRecords(STOP_FILE, stops, sizeof(Stop), &stopCount) ||
        !loadRecords(ROUTE_FILE, routes, sizeof(Route), &routeCount) ||
        !loadRouteTimes()) return;
    for (;;)
    {
        puts("\n--- ROUTE AND STOP MANAGEMENT ---\n"
             "1. Add Stop\n2. View Stops\n3. Create Route\n4. View Routes\n"
             "5. Deactivate Route\n6. Set / Update Stop Travel Times\n0. Return");
        if (!input("Choice: ", buffer, sizeof buffer)) return;
        choice = strtol(buffer, &end, 10);
        while (*end == ' ' || *end == '\t') ++end;
        if (*end || !*buffer) { puts("Invalid choice."); continue; }
        switch (choice)
        {
            case 1: addStop(); break;
            case 2: listStops(); break;
            case 3: addRoute(); break;
            case 4: listRoutes(); break;
            case 5: deactivateRoute(); break;
            case 6: setRouteTimes(); break;
            case 0: return;
            default: puts("Invalid choice."); break;
        }
    }
}
