/*
 * One-shot repair for the verified God of War installed-title metadata on the
 * test console. It changes no file on PS4 extended storage and never modifies
 * an entry whose identity or original values differ from the captured copy.
 *
 * The malformed SERVICE_ID_ADDCONT_ADD values and ShellCore exception match
 * the independent diagnosis by skimasklover/Relapse-RDR2-Fix. No code from
 * that project is included here.
 */
#include <ps5/klog.h>
#include <sqlite3.h>

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#ifndef APP_DB
#define APP_DB "/system_data/priv/mms/app.db"
#endif
#ifndef APPINFO_DB
#define APPINFO_DB "/system_data/priv/mms/appinfo.db"
#endif
#define TITLE_ID "CUSA07410"
#define CONTENT_ID "EP9000-CUSA07410_00-00000000GODOFWAR"
#define METADATA_ID "prior:external:4802991686070876588"
#define VALID_SERVICE_ID "EP9000-CUSA11480_00"
#ifndef BACKUP_DIR
#define BACKUP_DIR "/data/etaHEN/db-backups"
#endif

static int fail(sqlite3 *db, const char *step, int rc)
{
    klog_printf("service-id-repair: %s failed rc=%d detail=%s\n", step, rc,
                db ? sqlite3_errmsg(db) : sqlite3_errstr(rc));
    return -1;
}

static int exec_sql(sqlite3 *db, const char *sql, const char *step)
{
    int rc = sqlite3_exec(db, sql, NULL, NULL, NULL);
    return rc == SQLITE_OK ? 0 : fail(db, step, rc);
}

static int check_journal(sqlite3 *db, const char *schema)
{
    char sql[64];
    sqlite3_stmt *stmt = NULL;
    snprintf(sql, sizeof(sql), "PRAGMA %s.journal_mode", schema);
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    if (rc != SQLITE_OK)
        return fail(db, "read journal mode", rc);
    rc = sqlite3_step(stmt);
    const unsigned char *mode = rc == SQLITE_ROW ? sqlite3_column_text(stmt, 0) : NULL;
    int valid = mode && strcmp((const char *)mode, "delete") == 0;
    sqlite3_finalize(stmt);
    if (!valid)
        return fail(db, "expected DELETE journal mode for atomic ATTACH transaction", SQLITE_MISMATCH);
    return 0;
}

static int check_integrity(sqlite3 *db, const char *schema)
{
    char sql[64];
    sqlite3_stmt *stmt = NULL;
    snprintf(sql, sizeof(sql), "PRAGMA %s.integrity_check", schema);
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    if (rc != SQLITE_OK)
        return fail(db, "prepare integrity check", rc);
    rc = sqlite3_step(stmt);
    const unsigned char *result = rc == SQLITE_ROW ? sqlite3_column_text(stmt, 0) : NULL;
    int valid = result && strcmp((const char *)result, "ok") == 0;
    sqlite3_finalize(stmt);
    if (!valid)
        return fail(db, "database integrity check", SQLITE_CORRUPT);
    return 0;
}

static int backup_schema(sqlite3 *db, const char *schema, const char *path)
{
    sqlite3 *dest = NULL;
    int rc = sqlite3_open_v2(path, &dest,
                             SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, NULL);
    if (rc != SQLITE_OK) {
        fail(dest, "open backup", rc);
        sqlite3_close(dest);
        return -1;
    }
    sqlite3_backup *backup = sqlite3_backup_init(dest, "main", db, schema);
    if (!backup) {
        fail(dest, "start backup", sqlite3_errcode(dest));
        sqlite3_close(dest);
        return -1;
    }
    rc = sqlite3_backup_step(backup, -1);
    int finish_rc = sqlite3_backup_finish(backup);
    if (rc != SQLITE_DONE || finish_rc != SQLITE_OK) {
        fail(dest, "copy backup", finish_rc != SQLITE_OK ? finish_rc : rc);
        sqlite3_close(dest);
        return -1;
    }
    if (check_integrity(dest, "main")) {
        sqlite3_close(dest);
        return -1;
    }
    rc = sqlite3_close(dest);
    if (rc != SQLITE_OK)
        return fail(NULL, "close backup", rc);
    klog_printf("service-id-repair: backup verified %s\n", path);
    return 0;
}

static int ensure_backup_dir(void)
{
#ifndef HOST_TEST
    if (mkdir("/data/etaHEN", 0755) && errno != EEXIST)
        return -1;
#endif
    if (mkdir(BACKUP_DIR, 0755) && errno != EEXIST)
        return -1;
    return 0;
}

static int replace_exact_once(char *text, int index)
{
    char old[80], replacement[80];
    snprintf(old, sizeof(old), "\"SERVICE_ID_ADDCONT_ADD_%d\":\"\\r\\n  \"", index);
    snprintf(replacement, sizeof(replacement), "\"SERVICE_ID_ADDCONT_ADD_%d\":\"\"", index);
    char *position = strstr(text, old);
    if (!position || strstr(position + strlen(old), old))
        return -1;
    size_t old_length = strlen(old), new_length = strlen(replacement);
    memmove(position + new_length, position + old_length,
            strlen(position + old_length) + 1);
    memcpy(position, replacement, new_length);
    return 0;
}

static int check_appinfo_layout(sqlite3 *db)
{
    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(db,
        "SELECT COUNT(*) FROM meta.tbl_appinfo WHERE titleId=? "
        "AND key LIKE 'SERVICE_ID_ADDCONT_ADD_%'", -1, &stmt, NULL);
    if (rc != SQLITE_OK)
        return fail(db, "prepare service-ID count", rc);
    sqlite3_bind_text(stmt, 1, TITLE_ID, -1, SQLITE_STATIC);
    rc = sqlite3_step(stmt);
    int count = rc == SQLITE_ROW ? sqlite3_column_int(stmt, 0) : -1;
    sqlite3_finalize(stmt);
    if (count != 7)
        return fail(db, "expected seven service-ID records", SQLITE_MISMATCH);
    rc = sqlite3_prepare_v2(db,
        "SELECT COUNT(*) FROM meta.tbl_appinfo WHERE titleId=? "
        "AND metaDataId=? AND key='SERVICE_ID_ADDCONT_ADD_1' AND val=?",
        -1, &stmt, NULL);
    if (rc != SQLITE_OK)
        return fail(db, "prepare first service-ID check", rc);
    sqlite3_bind_text(stmt, 1, TITLE_ID, -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 2, METADATA_ID, -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 3, VALID_SERVICE_ID, -1, SQLITE_STATIC);
    rc = sqlite3_step(stmt);
    count = rc == SQLITE_ROW ? sqlite3_column_int(stmt, 0) : -1;
    sqlite3_finalize(stmt);
    if (count != 1)
        return fail(db, "preserved first appinfo service-ID check", SQLITE_MISMATCH);
    return 0;
}

static int repair(sqlite3 *db)
{
    if (check_appinfo_layout(db))
        return -1;
    sqlite3_stmt *stmt = NULL;
    const char *select =
        "SELECT contentId, AppInfoJson, ps4serviceIdAddCont1, "
        "ps4serviceIdAddCont2, ps4serviceIdAddCont3, "
        "ps4serviceIdAddCont4, ps4serviceIdAddCont5, "
        "ps4serviceIdAddCont6, ps4serviceIdAddCont7 "
        "FROM tbl_contentinfo WHERE titleId=?";
    int rc = sqlite3_prepare_v2(db, select, -1, &stmt, NULL);
    if (rc != SQLITE_OK)
        return fail(db, "prepare title lookup", rc);
    sqlite3_bind_text(stmt, 1, TITLE_ID, -1, SQLITE_STATIC);
    rc = sqlite3_step(stmt);
    if (rc != SQLITE_ROW || !sqlite3_column_text(stmt, 0) ||
        strcmp((const char *)sqlite3_column_text(stmt, 0), CONTENT_ID) ||
        !sqlite3_column_text(stmt, 1) ||
        !sqlite3_column_text(stmt, 2) ||
        strcmp((const char *)sqlite3_column_text(stmt, 2), "CUSA11480")) {
        sqlite3_finalize(stmt);
        return fail(db, "title identity check", SQLITE_MISMATCH);
    }
    for (int i = 3; i < 9; ++i) {
        if (sqlite3_column_type(stmt, i) != SQLITE_NULL) {
            sqlite3_finalize(stmt);
            return fail(db, "expected NULL unused service-ID columns", SQLITE_MISMATCH);
        }
    }
    const char *source = (const char *)sqlite3_column_text(stmt, 1);
    char *old_json = strdup(source);
    char *new_json = strdup(source);
    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    if (!old_json || !new_json || rc != SQLITE_DONE) {
        free(old_json);
        free(new_json);
        return fail(db, "unique title or allocation check", SQLITE_MISMATCH);
    }
    if (!strstr(new_json,
                "\"SERVICE_ID_ADDCONT_ADD_1\":\"" VALID_SERVICE_ID "\"")) {
        free(old_json);
        free(new_json);
        return fail(db, "preserved first service ID check", SQLITE_MISMATCH);
    }
    for (int i = 2; i <= 7; ++i) {
        if (replace_exact_once(new_json, i)) {
            free(old_json);
            free(new_json);
            return fail(db, "malformed JSON field check", SQLITE_MISMATCH);
        }
    }

    rc = sqlite3_prepare_v2(db,
        "UPDATE tbl_contentinfo SET AppInfoJson=? "
        "WHERE titleId=? AND contentId=? AND AppInfoJson=?", -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        free(old_json);
        free(new_json);
        return fail(db, "prepare JSON update", rc);
    }
    sqlite3_bind_text(stmt, 1, new_json, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, TITLE_ID, -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 3, CONTENT_ID, -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 4, old_json, -1, SQLITE_TRANSIENT);
    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    free(old_json);
    free(new_json);
    if (rc != SQLITE_DONE || sqlite3_changes(db) != 1)
        return fail(db, "JSON update", rc == SQLITE_DONE ? SQLITE_MISMATCH : rc);

    rc = sqlite3_prepare_v2(db,
        "UPDATE meta.tbl_appinfo SET val='' "
        "WHERE titleId=? AND metaDataId=? AND key=? AND val=?", -1, &stmt, NULL);
    if (rc != SQLITE_OK)
        return fail(db, "prepare appinfo update", rc);
    for (int i = 2; i <= 7; ++i) {
        char key[40];
        snprintf(key, sizeof(key), "SERVICE_ID_ADDCONT_ADD_%d", i);
        sqlite3_bind_text(stmt, 1, TITLE_ID, -1, SQLITE_STATIC);
        sqlite3_bind_text(stmt, 2, METADATA_ID, -1, SQLITE_STATIC);
        sqlite3_bind_text(stmt, 3, key, -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 4, "\r\n  ", -1, SQLITE_STATIC);
        rc = sqlite3_step(stmt);
        int changed = sqlite3_changes(db);
        sqlite3_reset(stmt);
        sqlite3_clear_bindings(stmt);
        if (rc != SQLITE_DONE || changed != 1) {
            sqlite3_finalize(stmt);
            return fail(db, "appinfo update", rc == SQLITE_DONE ? SQLITE_MISMATCH : rc);
        }
    }
    sqlite3_finalize(stmt);
    if (check_integrity(db, "main") || check_integrity(db, "meta"))
        return -1;
    return 0;
}

int main(void)
{
    sqlite3 *db = NULL;
    int rc = sqlite3_open_v2(APP_DB, &db, SQLITE_OPEN_READWRITE, NULL);
    if (rc != SQLITE_OK) {
        fail(db, "open app.db", rc);
        sqlite3_close(db);
        return 1;
    }
    sqlite3_busy_timeout(db, 3000);
    if (exec_sql(db, "ATTACH DATABASE '" APPINFO_DB "' AS meta", "attach appinfo.db") ||
        check_journal(db, "main") || check_journal(db, "meta") ||
        check_integrity(db, "main") || check_integrity(db, "meta")) {
        sqlite3_close(db);
        return 1;
    }
    if (ensure_backup_dir()) {
        klog_printf("service-id-repair: cannot create backup directory errno=%d\n", errno);
        sqlite3_close(db);
        return 1;
    }
    char app_backup[160], meta_backup[160];
    long stamp = (long)time(NULL);
    int pid = (int)getpid();
    snprintf(app_backup, sizeof(app_backup), BACKUP_DIR "/gow-%ld-%d-app.db", stamp, pid);
    snprintf(meta_backup, sizeof(meta_backup), BACKUP_DIR "/gow-%ld-%d-appinfo.db", stamp, pid);
    if (backup_schema(db, "main", app_backup) ||
        backup_schema(db, "meta", meta_backup)) {
        sqlite3_close(db);
        return 1;
    }
    if (exec_sql(db, "BEGIN IMMEDIATE", "begin atomic repair")) {
        sqlite3_close(db);
        return 1;
    }
    if (repair(db)) {
        (void)exec_sql(db, "ROLLBACK", "roll back repair");
        sqlite3_close(db);
        return 1;
    }
    if (exec_sql(db, "COMMIT", "commit atomic repair")) {
        (void)exec_sql(db, "ROLLBACK", "roll back failed commit");
        sqlite3_close(db);
        return 1;
    }
    klog_printf("service-id-repair: repaired six whitespace-only God of War service IDs; backups: %s and %s\n",
                app_backup, meta_backup);
    sqlite3_close(db);
    return 0;
}
