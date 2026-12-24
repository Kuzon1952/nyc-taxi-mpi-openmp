// common.h - shared code for all 4 versions (seq, omp, mpi_omp)
//
// Dataset: NYC Taxi Trip Duration (Kaggle), train.csv, ~1.46 million trips.
// Line format:
// id,vendor_id,pickup_datetime,dropoff_datetime,passenger_count,
// pickup_longitude,pickup_latitude,dropoff_longitude,dropoff_latitude,
// store_and_fwd_flag,trip_duration
//
// Task: for every trip compute the distance (haversine formula),
// then group trips by pickup HOUR (0..23) and by DAY OF WEEK (Mon..Sun)
// and find: number of trips, average duration, average distance, average speed.
//
// All sums are INTEGERS (seconds and meters). Integer addition gives the same
// result in any order, so every parallel version prints exactly the same
// output as the sequential one.

#pragma once
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>

// ---------- results ----------
struct Stats {
    long long hour_count[24] = {0}, hour_dur[24] = {0}, hour_dist[24] = {0};
    long long day_count[7]  = {0}, day_dur[7]  = {0}, day_dist[7]  = {0};
    long long bad = 0;  // skipped (invalid) trips
};

// number of long long values in Stats (used by MPI_Reduce)
const int STATS_SIZE = sizeof(Stats) / sizeof(long long);

// add b into a (used to merge results of threads)
inline void add_stats(Stats& a, const Stats& b) {
    long long* pa = (long long*)&a;
    const long long* pb = (const long long*)&b;
    for (int i = 0; i < STATS_SIZE; i++) pa[i] += pb[i];
}

// ---------- math ----------
// distance between two points on Earth in meters (haversine formula)
inline double haversine(double lon1, double lat1, double lon2, double lat2) {
    const double R = 6371000.0;            // Earth radius, meters
    const double D = M_PI / 180.0;         // degrees -> radians
    double dlat = (lat2 - lat1) * D;
    double dlon = (lon2 - lon1) * D;
    double a = sin(dlat / 2) * sin(dlat / 2) +
               cos(lat1 * D) * cos(lat2 * D) * sin(dlon / 2) * sin(dlon / 2);
    return 2 * R * asin(sqrt(a));
}

// day of week: 0 = Monday ... 6 = Sunday (Sakamoto's method)
inline int day_of_week(int y, int m, int d) {
    static const int t[] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
    if (m < 3) y -= 1;
    int w = (y + y / 4 - y / 100 + y / 400 + t[m - 1] + d) % 7;  // 0 = Sunday
    return (w + 6) % 7;                                         // 0 = Monday
}

// ---------- one line ----------
// skip n fields (move pointer after n commas)
inline const char* skip_fields(const char* p, int n) {
    while (n > 0 && *p) { if (*p == ',') n--; p++; }
    return p;
}

// process one CSV line [p, end) and add it to s
inline void process_line(const char* p, Stats& s) {
    if (strncmp(p, "id,", 3) == 0) return;  // header line

    p = skip_fields(p, 2);                     // skip id, vendor_id
    int year  = atoi(p);                       // "2016-03-14 17:24:55"
    int month = atoi(p + 5);
    int day   = atoi(p + 8);
    int hour  = atoi(p + 11);
    p = skip_fields(p, 3);                     // skip pickup, dropoff, passengers

    char* q;
    double lon1 = strtod(p, &q);  p = q + 1;
    double lat1 = strtod(p, &q);  p = q + 1;
    double lon2 = strtod(p, &q);  p = q + 1;
    double lat2 = strtod(p, &q);  p = q + 1;
    p = skip_fields(p, 1);                     // skip store_and_fwd_flag
    long long dur = atoll(p);                  // trip_duration, seconds

    long long dist = llround(haversine(lon1, lat1, lon2, lat2));  // meters

    // filter bad data: 1 min .. 6 hours, 100 m .. 100 km
    if (dur < 60 || dur > 6 * 3600 || dist < 100 || dist > 100000 ||
        hour < 0 || hour > 23) {
        s.bad++;
        return;
    }

    int wd = day_of_week(year, month, day);
    s.hour_count[hour]++;  s.hour_dur[hour] += dur;  s.hour_dist[hour] += dist;
    s.day_count[wd]++;     s.day_dur[wd]    += dur;  s.day_dist[wd]    += dist;
}

// ---------- a part of the file ----------
// Process every line that STARTS inside [begin, end) of the text.
// Splitting the file into parts at any byte is safe: a line that is cut
// belongs to the part where it starts.
inline void process_range(const std::string& text, size_t begin, size_t end,
                          Stats& s) {
    size_t pos = begin;
    if (pos > 0 && text[pos - 1] != '\n') {      // we are in the middle of a line
        pos = text.find('\n', pos);              // -> go to the next line
        pos = (pos == std::string::npos) ? text.size() : pos + 1;
    }
    while (pos < end) {
        size_t nl = text.find('\n', pos);
        if (nl == std::string::npos) nl = text.size();
        if (nl > pos) process_line(text.c_str() + pos, s);
        pos = nl + 1;
    }
}

// ---------- file and output ----------
inline std::string read_file(const char* path) {
    std::ifstream f(path, std::ios::binary);
    if (!f) { fprintf(stderr, "cannot open %s\n", path); exit(1); }
    std::stringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

inline void print_stats(const Stats& s) {
    printf("hour  trips    avg_dur_s  avg_dist_km  avg_speed_kmh\n");
    for (int h = 0; h < 24; h++) {
        long long c = s.hour_count[h];
        if (c == 0) continue;
        printf("%4d  %7lld  %9.1f  %11.3f  %13.2f\n", h, c,
               (double)s.hour_dur[h] / c, (double)s.hour_dist[h] / c / 1000.0,
               3.6 * s.hour_dist[h] / s.hour_dur[h]);
    }
    const char* names[] = {"Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"};
    printf("\nday   trips    avg_dur_s  avg_dist_km  avg_speed_kmh\n");
    for (int d = 0; d < 7; d++) {
        long long c = s.day_count[d];
        if (c == 0) continue;
        printf("%-4s  %7lld  %9.1f  %11.3f  %13.2f\n", names[d], c,
               (double)s.day_dur[d] / c, (double)s.day_dist[d] / c / 1000.0,
               3.6 * s.day_dist[d] / s.day_dur[d]);
    }
    long long total = 0;
    for (int h = 0; h < 24; h++) total += s.hour_count[h];
    printf("\ntotal valid trips: %lld, skipped: %lld\n", total, s.bad);
}
