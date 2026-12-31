#include <gio/gio.h>
#include <glib.h>
#include <stdio.h>
#include <string.h>

#define INITIAL_DELAY_MS 800
#define RETRY_DELAY_SECONDS 8
#define MAX_ATTEMPTS 15

typedef struct {
    GVolume *volume;
    guint attempts;
    guint timer_id;
    gulong removed_id;
    gboolean removed;
} MountJob;

static void mount_job_free(MountJob *job) {
    if (job->timer_id != 0) {
        g_source_remove(job->timer_id);
        job->timer_id = 0;
    }
    if (job->volume != NULL) {
        if (job->removed_id != 0)
            g_signal_handler_disconnect(job->volume, job->removed_id);
        g_object_unref(job->volume);
    }
    g_free(job);
}

static gboolean is_phone_volume(GVolume *volume) {
    static const char *prefixes[] = {"mtp://", "gphoto2://", "afc://", NULL};
    GFile *root = g_volume_get_activation_root(volume);
    if (root == NULL)
        return FALSE;
    char *uri = g_file_get_uri(root);
    g_object_unref(root);
    if (uri == NULL)
        return FALSE;
    gboolean result = FALSE;
    for (int i = 0; prefixes[i] != NULL; i++) {
        if (g_str_has_prefix(uri, prefixes[i])) {
            result = TRUE;
            break;
        }
    }
    g_free(uri);
    return result;
}

static gboolean volume_is_mounted(GVolume *volume) {
    GMount *mount = g_volume_get_mount(volume);
    if (mount == NULL)
        return FALSE;
    g_object_unref(mount);
    return TRUE;
}

static gboolean start_mount(gpointer data);

static void on_mount_finished(GObject *source, GAsyncResult *res, gpointer user_data) {
    MountJob *job = user_data;
    GError *error = NULL;
    if (g_volume_mount_finish(G_VOLUME(source), res, &error)) {
        char *name = g_volume_get_name(job->volume);
        g_print("mounted %s\n", name != NULL ? name : "phone");
        g_free(name);
        mount_job_free(job);
        return;
    }
    g_print("attempt %u failed: %s\n", job->attempts,
            error != NULL ? error->message : "unknown error");
    g_clear_error(&error);
    if (!job->removed && !volume_is_mounted(job->volume) && job->attempts < MAX_ATTEMPTS) {
        job->attempts++;
        job->timer_id = g_timeout_add_seconds(RETRY_DELAY_SECONDS, start_mount, job);
    } else {
        mount_job_free(job);
    }
}

static gboolean start_mount(gpointer data) {
    MountJob *job = data;
    job->timer_id = 0;
    if (job->removed || volume_is_mounted(job->volume) || !g_volume_can_mount(job->volume)) {
        mount_job_free(job);
        return G_SOURCE_REMOVE;
    }
    GMountOperation *operation = g_mount_operation_new();
    g_volume_mount(job->volume, G_MOUNT_MOUNT_NONE, operation, NULL, on_mount_finished, job);
    g_object_unref(operation);
    return G_SOURCE_REMOVE;
}

static void on_volume_removed(GVolume *volume, gpointer user_data) {
    (void)volume;
    MountJob *job = user_data;
    job->removed = TRUE;
    job->removed_id = 0;
}

static void schedule_mount(GVolume *volume, guint delay_ms, guint attempts) {
    if (!is_phone_volume(volume) || volume_is_mounted(volume))
        return;
    MountJob *job = g_new0(MountJob, 1);
    job->volume = g_object_ref(volume);
    job->attempts = attempts;
    job->removed_id = g_signal_connect(volume, "removed", G_CALLBACK(on_volume_removed), job);
    job->timer_id = g_timeout_add(delay_ms, start_mount, job);
}

static void on_volume_added(GVolumeMonitor *monitor, GVolume *volume, gpointer user_data) {
    (void)monitor;
    (void)user_data;
    schedule_mount(volume, INITIAL_DELAY_MS, 1);
}

int main(void) {
    setvbuf(stdout, NULL, _IOLBF, 0);
    GVolumeMonitor *monitor = g_volume_monitor_get();
    g_signal_connect(monitor, "volume-added", G_CALLBACK(on_volume_added), NULL);

    GList *volumes = g_volume_monitor_get_volumes(monitor);
    for (GList *l = volumes; l != NULL; l = l->next) {
        schedule_mount(G_VOLUME(l->data), INITIAL_DELAY_MS, 1);
        g_object_unref(l->data);
    }
    g_list_free(volumes);

    GMainLoop *loop = g_main_loop_new(NULL, FALSE);
    g_main_loop_run(loop);
    return 0;
}
