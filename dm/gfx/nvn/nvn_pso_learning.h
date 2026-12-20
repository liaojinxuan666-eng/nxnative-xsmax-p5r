// Asynchronous per-user PSO warmup recorder: appends newly observed shader / PSO rows
// (S/R/C) to Documents/pso_user.tsv so subsequent launches warm up discovered pipelines.
#pragma once
#include <pthread.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    uint64_t attempted, accepted, written, dropped, failed;
} pso_learning_stats;

static pthread_mutex_t g_psol_mu = PTHREAD_MUTEX_INITIALIZER;
static NSMutableSet<NSString *> *g_psol_seen;
static NSMutableArray<NSString *> *g_psol_queue;
static NSString *g_psol_file;
static pso_learning_stats g_psol_stats;
static int g_psol_started;

static void pso_learning_start(void) {
    pthread_mutex_lock(&g_psol_mu);
    if (g_psol_started) { pthread_mutex_unlock(&g_psol_mu); return; }
    g_psol_started = 1;
    g_psol_seen = [NSMutableSet set];
    g_psol_queue = [NSMutableArray array];
    NSString *path = pso_user_path();
    g_psol_file = path;
    if (path) {
        NSString *txt = [NSString stringWithContentsOfFile:path encoding:NSUTF8StringEncoding error:nil];
        if (txt) {
            for (NSString *ln in [txt componentsSeparatedByString:@"\n"]) {
                if (ln.length && ![ln hasPrefix:@"#"]) [g_psol_seen addObject:ln];
            }
        }
    }
    pthread_mutex_unlock(&g_psol_mu);
}

static void pso_learning_flush_locked(void) {
    if (!g_psol_file || !g_psol_queue.count) return;
    NSArray<NSString *> *batch = [g_psol_queue copy];
    [g_psol_queue removeAllObjects];
    NSString *path = g_psol_file;
    pthread_mutex_unlock(&g_psol_mu);

    FILE *f = fopen(path.fileSystemRepresentation, "a");
    if (f) {
        for (NSString *line in batch) {
            fputs(line.UTF8String, f);
            fputc('\n', f);
        }
        fclose(f);
        pthread_mutex_lock(&g_psol_mu);
        g_psol_stats.written += batch.count;
    } else {
        pthread_mutex_lock(&g_psol_mu);
        g_psol_stats.failed += batch.count;
    }
}

static void pso_user_record(const char *fmt, ...) {
    char buf[512];
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    if (n <= 0) return;
    while (n > 0 && (buf[n - 1] == '\n' || buf[n - 1] == '\r')) buf[--n] = 0;
    if (!n) return;

    pthread_mutex_lock(&g_psol_mu);
    g_psol_stats.attempted++;
    if (!g_psol_started || !g_psol_file) {
        g_psol_stats.dropped++;
        pthread_mutex_unlock(&g_psol_mu);
        return;
    }
    NSString *line = [NSString stringWithUTF8String:buf];
    if (!line || [g_psol_seen containsObject:line]) {
        pthread_mutex_unlock(&g_psol_mu);
        return;
    }
    if (g_psol_queue.count >= 1024) {
        g_psol_stats.dropped++;
        pthread_mutex_unlock(&g_psol_mu);
        return;
    }
    [g_psol_seen addObject:line];
    [g_psol_queue addObject:line];
    g_psol_stats.accepted++;
    if (g_psol_queue.count >= 64) pso_learning_flush_locked();
    pthread_mutex_unlock(&g_psol_mu);
}

static pso_learning_stats pso_learning_snapshot(void) {
    pthread_mutex_lock(&g_psol_mu);
    pso_learning_stats s = g_psol_stats;
    pthread_mutex_unlock(&g_psol_mu);
    return s;
}

static void pso_learning_drain_timeout(int ms) {
    (void)ms;
    pthread_mutex_lock(&g_psol_mu);
    pso_learning_flush_locked();
    pthread_mutex_unlock(&g_psol_mu);
}
