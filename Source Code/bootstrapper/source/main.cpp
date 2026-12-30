/* Copyright (C) 2025 etaHEN / LightningMods

This program is free software; you can redistribute it and/or modify it
under the terms of the GNU General Public License as published by the
Free Software Foundation; either version 3, or (at your option) any
later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program; see the file COPYING. If not, see
<http://www.gnu.org/licenses/>.  */


/******************************************************************************
 * Standard and System Header Includes
 ******************************************************************************/
 #include <csignal>
 #include <dirent.h>
 #include <errno.h>
 #include <fcntl.h>
 #include <netinet/in.h>
 #include <pthread.h>
 #include <setjmp.h>
 #include <stdarg.h>
 #include <stdbool.h>
 #include <stdint.h>
 #include <stdio.h>
 #include <stdlib.h>
 #include <string.h>
 #include <sys/_iovec.h>
 #include <sys/mount.h>
 #include <sys/signal.h>
 #include <sys/socket.h>
 #include <sys/stat.h>
 #include <sys/sysctl.h>
 #include <sys/types.h>
 #include <sys/un.h>
 #include <sys/wait.h>
 #include <unistd.h>

#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <string.h>
#include <stdio.h>
#include <errno.h>
 
 /******************************************************************************
  * Custom Header Includes
  ******************************************************************************/
 #include <util.hpp>
 #include <freebsd-helper.h>
 
 extern "C" {
 #include "elfldr.h"
 #include "faulthandler.h"
 #include "hbldr.h"
 #include "pt.h"
 #include <ps5/klog.h>
 #include <ps5/kernel.h>

 pid_t elfldr_spawn(const char* cwd, int stdio, uint8_t* elf, const char* name);
 int sceKernelMprotect(void* addr, size_t len, int prot);

 extern uint8_t kstuff_legacy_start[];
 extern const unsigned int kstuff_legacy_size;
 extern uint8_t kstuff_14xx_start[];
 extern const unsigned int kstuff_14xx_size;


int sceNotificationSend(int userId, bool isLogged, const char* payload);
 }

 
const char json_payload[] =
     "{\n"
     "  \"rawData\": {\n"
     "    \"viewTemplateType\": \"InteractiveToastTemplateB\",\n"
     "    \"channelType\": \"Downloads\",\n"
     "    \"useCaseId\": \"IDC\",\n"
     "    \"toastOverwriteType\": \"No\",\n"
     "    \"isImmediate\": true,\n"
     "    \"priority\": 100,\n"
     "    \"viewData\": {\n"
     "      \"icon\": {\n"
     "        \"type\": \"Url\",\n"
     "        \"parameters\": {\n"
     "          \"url\": \"/user/data/etaHEN/etahen.png\"\n"
     "        }\n"
     "      },\n"
     "      \"message\": {\n"
     "        \"body\": \"etaHEN is starting...\"\n"
     "      },\n"
     "      \"subMessage\": {\n"
     "        \"body\": \"Please Wait For The Welcome Message\"\n"
     "      },\n"
     "      \"actions\": [\n"
     "        {\n"
     "          \"actionName\": \"Go to Debug Settings\",\n"
     "          \"actionType\": \"DeepLink\",\n"
     "          \"defaultFocus\": true,\n"
     "          \"parameters\": {\n"
     "            \"actionUrl\": \"pssettings:play?function=debug_settings\"\n"
     "          }\n"
     "        }\n"
     "      ]\n"
     "    },\n"
     "    \"platformViews\": {\n"
     "      \"previewDisabled\": {\n"
     "        \"viewData\": {\n"
     "          \"icon\": {\n"
     "            \"type\": \"Predefined\",\n"
     "            \"parameters\": {\n"
     "              \"icon\": \"download\"\n"
     "            }\n"
     "          },\n"
     "          \"message\": {\n"
     "            \"body\": \"etaHEN is starting...\"\n"
     "          }\n"
     "        }\n"
     "      }\n"
     "    }\n"
     "  },\n"
     "  \"createdDateTime\": \"2025-12-14T03:14:51.473Z\",\n"
     "  \"localNotificationId\": \"588193127\"\n"
     "}";
 
 /******************************************************************************
  * Macros and Constants
  ******************************************************************************/
 #define QAFLAGS_SIZE 16
 #define USER_SERVICE_ID 0x80000011
 #define SYSTEM_SERVICE_ID 0x80000010
 #define LNC_UTIL_ERROR_ALREADY_RUNNING 0x8094000c
 #define LNC_ERROR_APP_NOT_FOUND 0x80940031
 #define ENTRYPOINT_OFFSET 0x70
 
 #define PROCESS_LAUNCHED 1
 
 #define LOOB_BUILDER_SIZE 21
 #define LOOP_BUILDER_TARGET_OFFSET 3
 
 #define USLEEP_NID "QcteRwbsnV0"
 
 #define LOOKUP_SYMBOL(resolver, sym) \
   resolver_lookup_symbol(resolver, sym, strlen(sym))
   
 #define SET_FUNCTION_ADDRESS(resolver, function) \
   *(void **)&(function) = \
       (void *)LOOKUP_SYMBOL(resolver, #function) /* NOLINT */
 
 #define BUILD_IOVEC(str) \
   { .iov_base = (str), .iov_length = __builtin_strlen(str) + 1 }
 
 /******************************************************************************
  * Type Definitions and Structures
  ******************************************************************************/
 typedef struct {
   int32_t type;             // 0x00
   int32_t req_id;           // 0x04
   int32_t priority;         // 0x08
   int32_t msg_id;           // 0x0C
   int32_t target_id;        // 0x10
   int32_t user_id;          // 0x14
   int32_t unk1;             // 0x18
   int32_t unk2;             // 0x1C
   int32_t app_id;           // 0x20
   int32_t error_num;        // 0x24
   int32_t unk3;             // 0x28
   char use_icon_image_uri;  // 0x2C
   char message[1024];       // 0x2D
   char uri[1024];           // 0x42D
   char unkstr[1024];        // 0x82D
 } OrbisNotificationRequest; // Size = 0xC30
 
 typedef enum {
   Flag_None = 0,
   SkipLaunchCheck = 1,
   SkipResumeCheck = 1,
   SkipSystemUpdateCheck = 2,
   RebootPatchInstall = 4,
   VRMode = 8,
   NonVRMode = 16,
   Pft = 32UL,
   RaIsConfirmed = 64UL,
   ShellUICheck = 128UL
 } Flag;
 
 typedef struct {
   uint32_t sz;
   int user_id;
   uint32_t app_opt;
   uint64_t crash_report;
   Flag check_flag;
 } LncAppParam;
 
 typedef struct {
   const void *iov_base;
   size_t iov_length;
 } iovec_t;
 
 typedef struct FileDescriptors {
   int fd = 1;
 } FileDescriptor;
 
 typedef struct {
   uint64_t pad0;
   char version_str[0x1C];
   uint32_t version;
   uint64_t pad1;
 } OrbisKernelSwVersion;
 
 typedef struct {
   char prefix[14];  // "etaHEN_PLUGIN" + null terminator
   char titleID[10]; // 4 uppercase letters, 5 numbers, and a null terminator
   char plugin_version[5];
 } CustomPluginHeader;
 
 typedef struct app_info {
   uint32_t app_id;
   uint64_t unknown1;
   uint32_t app_type;
   char     title_id[10];
   char     unknown2[0x3c];
 } app_info_t;
 
 /******************************************************************************
  * External Declarations
  ******************************************************************************/
 extern "C" {
     int sceKernelSendNotificationRequest(int32_t device,
                                          OrbisNotificationRequest *req,
                                          size_t size, int32_t blocking);
     int sceUserServiceGetForegroundUser(uint32_t *userId);
     int sceLncUtilLaunchApp(const char *tid, const char *argv[],
                             LncAppParam *param);
     uint32_t sceLncUtilKillApp(uint32_t appId);
     int sceSystemServiceGetAppId(const char *titleId);
     int sceUserServiceInitialize(void *param);
     int sceKernelGetProsperoSystemSwVersion(OrbisKernelSwVersion *sw);
     int unmount(const char *path, int flags);
     int sceKernelGetAppInfo(int pid, app_info_t *title);
     int sceKernelGetProcessName(int pid, char *name);
     int sceKernelGetOpenPsIdForSystem(void *psid);
     int sceKernelIsGenuineDevKit();

     bool devkit_byepervisor(void);
     void notify(const char *text, ...) {
      OrbisNotificationRequest req;
      va_list args;
    
      memset(&req, 0, sizeof(OrbisNotificationRequest));
    
      // Process args
      va_start(args, text);
      vsnprintf(req.message, sizeof(req.message), text, args);
      va_end(args);
    
      req.type = 0;
      req.unk3 = 0;
      req.use_icon_image_uri = 1;
      req.target_id = -1;
      snprintf(req.uri, sizeof(req.uri), "cxml://psnotification/tex_icon_system");
    
      printf("Notify: %s\n", req.message);
      sceKernelSendNotificationRequest(0, &req, sizeof(req), 0);
    }
    
 }
 
 extern int _write(int fd, const void *, size_t); // NOLINT
 extern ssize_t _read(int, void *, size_t);       // NOLINT
 
 extern const unsigned int daemon_size;
 extern uint8_t daemon_start[];
 extern uint8_t util_start[];
 extern const unsigned int util_size;
 extern uint8_t store_png_start;
 extern const unsigned int store_png_size;
 extern uint8_t sicon_start[];
 extern const unsigned int sicon_size;
 extern uint8_t webman_icon_start[];
 extern const unsigned int webman_icon_size;
 
 /******************************************************************************
  * Global Variables
  ******************************************************************************/
 int plugin_count = 0;
 char buff[255];
 char **loaded_filenames = NULL;
 jmp_buf g_catch_buf;
 FileDescriptor sock;
 
 // Constants
 static const int LOGGER_PORT = 9021;
 static const int STDOUT = 1;
 static const int STDERR = 2;
 
 /******************************************************************************
  * Function Prototypes
  ******************************************************************************/
 void write_embedded_assets();
 bool if_exists(const char *path);
 void notify(const char *text, ...);
 pid_t find_pid(const char *name);
static void cleanup(void);
 FileDescriptor FileDescriptor_init(int fd);
 int initStdout();
 void release(FileDescriptor *fd);
 void patch_app_db(void);
 bool is_valid_plugin(const unsigned char *file_buffer);
 uint8_t *get_elf_header_address(unsigned char *file_buffer);
 static bool remount(const char *dev, const char *path);
 
 /******************************************************************************
  * Function Implementations
  ******************************************************************************/
 extern uint8_t shellui_prx_start[];
 extern const unsigned int shellui_prx_size;

  void write_embedded_assets() {
    mkdir("/data/etaHEN/", 0777);
    mkdir("/data/etaHEN/assets/", 0777);
#if 0
    int fd = open("/system_ex/common_ex/lib/shell.prx", O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (fd == -1) {
        perror("open failed");
        return;
    }
    if (write(fd, &shellui_prx_start, shellui_prx_size) == -1) {
        perror("write failed");
        return;
    }
    close(fd);
#endif
    if (!if_exists("/data/etaHEN/assets/store.png")) {
      int fd = open("/data/etaHEN/assets/store.png", O_WRONLY | O_CREAT | O_TRUNC, 0666);
      if (fd == -1) {
        perror("open failed");
        return;
      }
      if (write(fd, & store_png_start, store_png_size) == -1) {
        perror("write failed");
      }
      close(fd);
    }

    if (!if_exists("/data/etaHEN/assets/webMAN.png")) {
      int fd = open("/data/etaHEN/assets/webMAN.png", O_WRONLY | O_CREAT | O_TRUNC, 0666);
      if (fd == -1) {
        perror("open failed");
        return;
      }
      if (write(fd, & webman_icon_start, webman_icon_size) == -1) {
        perror("write failed");
      }
      close(fd);
    }

    // Publish the icon into the system asset namespace used by HomeUI and the
    // SettingsPlugin image resolver. Refresh it on every bootstrap start.
    {
      mkdir("/system_ex/vsh_asset", 0777);
      int fd = open("/system_ex/vsh_asset/onionhen.png",
                    O_WRONLY | O_CREAT | O_TRUNC, 0666);
      if (fd == -1) {
        klog_printf("[launcher-icon] open failed for system icon: errno=%d\n", errno);
      } else {
        const ssize_t written = write(fd, sicon_start, sicon_size);
        if (written != (ssize_t)sicon_size) {
          klog_printf("[launcher-icon] write failed: bytes=%ld expected=%u errno=%d\n",
                      (long)written, sicon_size, errno);
        } else {
          klog_printf("[launcher-icon] wrote %u bytes to /system_ex/vsh_asset/onionhen.png\n",
                      sicon_size);
        }
        close(fd);
      }
    }

    // RNPS Settings resolves the menu icon by key inside its own texture
    // directory. The bundle patch redirects that key to this NG artwork.
    {
      const char *settings_icon =
          "/system_ex/rnps/apps/NPXS40008/assets/src/modules/categoriesList/"
          "assets/texture/etahen_sicon.png";
      int fd = open(settings_icon, O_WRONLY | O_CREAT | O_TRUNC, 0666);
      if (fd == -1) {
        klog_printf("[settings-icon] open failed: errno=%d\n", errno);
      } else {
        const ssize_t written = write(fd, sicon_start, sicon_size);
        if (written != (ssize_t)sicon_size)
          klog_printf("[settings-icon] write failed: bytes=%ld expected=%u errno=%d\n",
                      (long)written, sicon_size, errno);
        else
          klog_printf("[settings-icon] installed %u bytes\n", sicon_size);
        close(fd);
      }
    }
}

  bool is_elf_header(const uint8_t* data)
  {
      uint8_t header[] = { 0x7f, 'E', 'L', 'F' };

      return !memcmp(data, header, 4);
  }


  #define ETAHEN_KSTUFF_STATUS_PATH "/data/etaHEN/kstuff.status"
  #define ETAHEN_AUTOLOAD_READY_PATH "/system_tmp/etahen_autoload_ready"

#ifndef MSG_NOSIGNAL
#define MSG_NOSIGNAL 0x20000
#endif

struct embedded_kstuff {
    const uint8_t* address;
    size_t size;
    const char* variant;
};

static bool select_embedded_kstuff(uint32_t fw_code, embedded_kstuff* selected) {
    if (!selected) {
        return false;
    }
    // Upstream v1.06 uses different fixed-at-build-time kernel paths for
    // firmware 14.xx and earlier firmware. Never try one image as a fallback.
    if (fw_code >= 0x1400) {
        *selected = {kstuff_14xx_start, kstuff_14xx_size, "14.xx"};
    } else {
        *selected = {kstuff_legacy_start, kstuff_legacy_size, "13.60-and-below"};
    }
    return selected->size >= 4 && is_elf_header(selected->address);
}

static bool kstuff_mprotect_available() {
    char probe[100];
    memset(probe, 0, sizeof(probe));
    return sceKernelMprotect(probe, sizeof(probe), 0x7) == 0;
}

/* Match OnionHEN's first-hop loading path: send the embedded ELF to the
 * already-running ps5-payload-dev elfldr on localhost:9021. This avoids
 * etaHEN's local sceKernelSpawn/ptrace ELF preparation path, which fails on
 * the 13.60 test console. */
static bool send_embedded_elf_to_elfldr(const char* label,
                                        const uint8_t* elf, size_t size) {
    if (!elf || size < 4) {
        errno = EINVAL;
        return false;
    }

    const int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) {
        klog_printf("%s: cannot create loader socket (errno=%d)\\n", label, errno);
        return false;
    }

    struct sockaddr_in addr = {};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(9021);
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (connect(fd, reinterpret_cast<struct sockaddr*>(&addr), sizeof(addr)) < 0) {
        klog_printf("%s: cannot connect to local elfldr:9021 (errno=%d)\\n", label, errno);
        close(fd);
        return false;
    }

    size_t sent = 0;
    while (sent < size) {
        const ssize_t count = send(fd, elf + sent, size - sent, MSG_NOSIGNAL);
        if (count <= 0) {
            klog_printf("%s: elfldr:9021 send failed after %zu/%zu bytes (errno=%d)\\n",
                        label, sent, size, errno);
            close(fd);
            return false;
        }
        sent += static_cast<size_t>(count);
    }
    close(fd);
    klog_printf("%s: sent %zu bytes to elfldr:9021\\n", label, sent);
    return true;
}

static pid_t wait_for_process(const char* process_name) {
    constexpr int max_attempts = 300; // 30 seconds, polled every 100 ms
    for (int attempt = 0; attempt < max_attempts; ++attempt) {
        const pid_t pid = find_pid(process_name);
        if (pid > 1)
            return pid;
        usleep(100000);
    }
    return -1;
}

static bool wait_for_embedded_kstuff(uint32_t expected_fw_code,
                                      bool require_fpkg_ready) {
    const int max_attempts = require_fpkg_ready ? 900 : 300;
    // Core startup: 30 seconds. Asynchronous FPKG installation: 90 seconds.
    for (int attempt = 0; attempt < max_attempts; ++attempt) {
        char status[128] = {};
        int fd = open(ETAHEN_KSTUFF_STATUS_PATH, O_RDONLY);
        if (fd >= 0) {
            ssize_t count = read(fd, status, sizeof(status) - 1);
            close(fd);
            if (count > 0) {
                status[count] = '\0';
                // Act only on a complete status record.
                if (status[count - 1] == '\n') {
                    char state[32] = {};
                    unsigned int loaded_fw_code = 0;
                    long status_pid = -1;
                    if (sscanf(status, "%31s %x %ld", state,
                               &loaded_fw_code, &status_pid) == 3 &&
                        status_pid > 1) {
                        const bool fpkg_error = strcmp(state, "ERROR_FPKG_INITIALIZATION") == 0;
                        if (strncmp(state, "ERROR_", 6) == 0 &&
                            (!fpkg_error || require_fpkg_ready)) {
                            notify("Bundled kstuff-ng initialization failed: %s", status);
                            return false;
                        }
                        if (loaded_fw_code != expected_fw_code) {
                            notify("Bundled kstuff-ng firmware mismatch. etaHEN: 0x%04X, kstuff: 0x%04X",
                                   expected_fw_code, loaded_fw_code);
                            return false;
                        }
                        const bool core_ready = strcmp(state, "READY") == 0 ||
                                                strcmp(state, "FPKG_READY") == 0 || fpkg_error;
                        if (core_ready &&
                            (!require_fpkg_ready || strcmp(state, "FPKG_READY") == 0)) {
                            if (kill((pid_t)status_pid, 0) == 0 &&
                                kstuff_mprotect_available())
                                return true;
                            klog_puts("kstuff-ng status seen; waiting for live process and mprotect capability.");
                        }
                        // STARTING and core READY before FPKG_READY are expected.
                    }
                    // A record without a valid process ID is ignored.
                }
            }
        }

        usleep(100000);
    }

    notify("Timed out waiting for bundled kstuff-ng %s.",
           require_fpkg_ready ? "FPKG readiness" : "core initialization");
    return false;
} 
 bool if_exists(const char *path) {
   struct stat buffer;
   return (stat(path, &buffer) == 0);
 }
 
 static bool remount(const char *dev, const char *path) {
   iovec_t iov[] = {BUILD_IOVEC("fstype"),    BUILD_IOVEC("exfatfs"),
                    BUILD_IOVEC("fspath"),    BUILD_IOVEC(path),
                    BUILD_IOVEC("from"),      BUILD_IOVEC(dev),
                    BUILD_IOVEC("large"),     BUILD_IOVEC("yes"),
                    BUILD_IOVEC("timezone"),  BUILD_IOVEC("static"),
                    BUILD_IOVEC("async"),     {NULL, 0},
                    BUILD_IOVEC("ignoreacl"), {NULL, 0}};
   return nmount((struct iovec *)iov, sizeof(iov) / sizeof(iov[0]),
                 MNT_UPDATE) == 0;
 }
 static void cleanup(void) { 
    if (sock.fd != -1) {
      close(sock.fd);
      sock.fd = -1;
    }
  
    // Notify user about cleanup
    notify("etaHEN has been cleaned up.");
  
    // Exit the program
    exit(0);
 }
 
 // FileDescriptor methods implementations
 FileDescriptor FileDescriptor_init(int fd) {
   FileDescriptor newFd;
   newFd.fd = fd;
   return newFd;
 }
 
 void release(FileDescriptor *fd) { 
   fd->fd = -1; 
 }
 
 // Stdout initialization logic
 int initStdout() {
   // Check for logging file existence logic here
   // For simplicity, I'm assuming it always exists
   char error_msg[500] = {0};
 
   sock.fd = -1;
   sock = FileDescriptor_init(socket(AF_INET, SOCK_STREAM, 0));
   if (sock.fd == -1) {
     snprintf(error_msg, sizeof(error_msg), "Failed to create socket: %s",
              strerror(errno));
     notify(error_msg);
     return -1;
   }
 
   int value = 1;
   if (setsockopt(sock.fd, SOL_SOCKET, SO_REUSEADDR, &value, sizeof(value)) < 0) {
     snprintf(error_msg, sizeof(error_msg), "Failed to set socket options: %s",
              strerror(errno));
     notify(error_msg);
     return -1;
   }
 
   struct sockaddr_in server_addr;
   (void)memset(&server_addr, 0, sizeof(server_addr));
   server_addr.sin_family = AF_INET;
   server_addr.sin_port = htons(LOGGER_PORT);
   server_addr.sin_addr.s_addr = 0;
 
   if (bind(sock.fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) != 0) {
     snprintf(error_msg, sizeof(error_msg), "Failed to bind socket: %s",
              strerror(errno));
     notify(error_msg);
     return -1;
   }
 
   if (listen(sock.fd, 1) != 0) {
     snprintf(error_msg, sizeof(error_msg), "Failed to listen on socket: %s",
              strerror(errno));
     notify(error_msg);
     return -1;
   }
 
   struct sockaddr client_addr;
   socklen_t addr_len = sizeof(client_addr);
   int conn = accept(sock.fd, &client_addr, &addr_len);
   if (conn != -1) {
     dup2(conn, STDOUT);
     dup2(conn, STDERR);
     close(conn);
     return conn;
   }
 
   snprintf(error_msg, sizeof(error_msg), "Failed to accept connection: %s",
            strerror(errno));
   notify(error_msg);
   return -1;
 }
 
 // Function to check if the file buffer contains a valid custom plugin header
 bool is_valid_plugin(const unsigned char *file_buffer) {
   // Check if the prefix matches
   if (strncmp((const char *)file_buffer, "etaHEN_PLUGIN", 13) != 0) {
     puts("Plugin header prefix does not match");
     return false;
   }
 
   // Validate the title ID format (4 uppercase letters followed by 4 numbers)
   const CustomPluginHeader *header = (const CustomPluginHeader *)file_buffer;
   for (int i = 0; i < 4; ++i) {
     if (header->titleID[i] < 'A' || header->titleID[i] > 'Z') {
       puts("Invalid plugin file: titleID must contain 4 uppercase letters as "
            "the start");
       return false;
     }
   }
   for (int i = 4; i < 9; ++i) {
     if (header->titleID[i] < '0' || header->titleID[i] > '9') {
       puts("Invalid plugin file: titleID must contain 5 numbers as the end");
       return false;
     }
   }
 
   // Ensure the title ID is null-terminated
   if (header->titleID[9] != '\0') {
     puts("Invalid plugin file: titleID must be null-terminated");
     return false;
   }
 
   for (int i = 0; i < 3; ++i) {
     if (header->plugin_version[i] == '.') {
       continue;
     } else if (header->plugin_version[i] < '0' ||
                header->plugin_version[i] > '9') {
       puts(
           "Invalid plugin file: version must be in the following format xx.xx");
       return false;
     }
   }
 
   return true;
 }
 
 // Function to return the address of the ELF header, skipping the custom plugin header
 uint8_t *get_elf_header_address(unsigned char *file_buffer) {
   // The ELF header should start right after the custom plugin header
   return file_buffer + sizeof(CustomPluginHeader);
 }
 

pid_t find_pid(const char * name) {
  int mib[4] = {
    CTL_KERN,
    KERN_PROC,
    KERN_PROC_PROC,
    0
  };
  size_t buf_size;
  void * buf;

  int pid = -1;
  // determine size of query response
  if (sysctl(mib, 4, NULL,&buf_size, NULL, 0)) {
    printf("sysctl failed: %s\n", strerror(errno));
    return -1;
  }

  // allocate memory for query response
  if (!(buf = malloc(buf_size))) {
    printf("malloc failed %s\n", strerror(errno));
    return -1;
  }

  // query the kernel for proc info
  if (sysctl(mib, 4, buf,&buf_size, NULL, 0)) {
    printf("sysctl failed: %s\n", strerror(errno));
    free(buf);
    return -1;
  }

  for (char * ptr = static_cast < char * > (buf); ptr < (static_cast < char * > (buf) + buf_size);) {
    struct kinfo_proc * ki = reinterpret_cast < struct kinfo_proc * > (ptr);
    ptr += ki->ki_structsize;

    if(strlen(ki->ki_comm) < 2)
      continue;

    if (strstr(ki->ki_comm, name) != NULL) {
      pid = ki->ki_pid;
      break;
    }
  }

  free(buf);

  return pid;
}

// kadorna1: the daemon can be visible before its Toolbox injection has
// finished. Do not autoload external ELFs while that injection is in flight.
static bool wait_for_autoload_ready(pid_t daemon_pid) {
    constexpr int max_attempts = 600; // 60 seconds, polled every 100 ms
    for (int attempt = 0; attempt < max_attempts; ++attempt) {
        if (if_exists(ETAHEN_AUTOLOAD_READY_PATH)) {
            unlink(ETAHEN_AUTOLOAD_READY_PATH);
            return true;
        }
        if (kill(daemon_pid, 0) != 0) {
            klog_printf("etaHEN daemon exited before autoload readiness (pid=%d).\n", daemon_pid);
            return false;
        }
        usleep(100000);
    }
    klog_puts("Timed out waiting for etaHEN daemon autoload readiness.");
    return false;
}

bool is_elf_file(const void* buffer, size_t size) {
    if (size < 4) return false;
    
    const unsigned char elf_magic[] = {0x7F, 'E', 'L', 'F'};
    return memcmp(buffer, elf_magic, 4) == 0;
}


bool load_plugin(const char *path, const char *filename, uint32_t fw_code)
{
  int fd = open(path, O_RDONLY);
  if (fd < 0)
  {
    perror("Failed to open file");
    return false;
  }

  struct stat st;
  if (fstat(fd, &st) != 0)
  {
    perror("Failed to get file stats");
    close(fd);
    return false;
  }
  // Allocate buffer and read the entire file.
  uint8_t *buf = (uint8_t *)malloc(st.st_size);
  if (!buf)
  {
    perror("Failed to allocate memory for Plugin file");
    close(fd);
    return false;
  }

  if (read(fd, buf, st.st_size) != st.st_size)
  {
    perror("Failed to read Plugin file");
    free(buf), buf = NULL;
    close(fd);
    return false;
  }
  close(fd);

  char pbuf[256];

  if (strstr(filename, ".elf") != NULL)
  {
    // Handle ELF plugin loading
    if (!is_elf_file(buf, st.st_size))
    {
      free(buf), buf = NULL;
      return false;
    }

    // kadorna1: on kstuff-ng firmware, use the same first-hop loader that
    // starts kstuff and the etaHEN services. The local spawn/ptrace path
    // fails on 13.60, and arbitrary ELFs have no etaHEN plugin title ID.
    if (fw_code >= 0x0300) {
      bool sent = send_embedded_elf_to_elfldr(filename, buf, st.st_size);
      free(buf);
      return sent;
    }

    const CustomPluginHeader *header = (const CustomPluginHeader *)buf;
    snprintf(pbuf, sizeof(pbuf), "/system_tmp/%s.PID", header->titleID);

    pid_t pid = -1;
    int f = open(pbuf, O_RDONLY);
    if (f >= 0)
    {
      char t[32];
      int r = read(f, t, sizeof(t) - 1);
      close(f);
      if (r > 0)
      {
        t[r] = 0;
        pid = atoi(t);
      }
    }

    if (pid > 0)
    {
      char name[32];
      if (sceKernelGetProcessName(pid, name) < 0)
      {
        printf("Stale plugin PID file detected for %s, removing\n", header->titleID);
        unlink(pbuf);
        pid = -1;
      }
    }

    printf("seeing if elf is running\n");
    if (pid > 0)
    {
      printf("killing pid %d\n", pid);
      if (kill(pid, SIGKILL))
        perror("kill");
      unlink(pbuf);
    }

    printf("loading elf %s\n", filename);
    pid = elfldr_spawn("/", sock.fd, buf, header->titleID);
    if (pid >= 0)
      printf("  Launched!\n");
    else
      printf("  Already Running!\n");

    free(buf), buf = NULL;

    f = open(pbuf, O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (f >= 0)
    {
      if (pid >= 0)
      {
        char t[32];
        int l = snprintf(t, sizeof(t), "%d", pid);
        write(f, t, l);
      }
      else
      {
        unlink(pbuf);
      }
      close(f);
    }

    return true;
  }

  if (st.st_size < (off_t)(sizeof(CustomPluginHeader) + 4) ||
      !is_valid_plugin(buf))
  {
    puts("Invalid plugin file.");
    free(buf), buf = NULL;
    return false;
  }

  puts("============== Plugin info ===============");
  const CustomPluginHeader *header = (const CustomPluginHeader *)buf;
  printf("Plugin Prefix: %s\n", header->prefix);
  printf("Plugin TitleID: %s\n", header->titleID);
  printf("Plugin Version: %s\n", header->plugin_version);
  puts("=========================================");

  snprintf(pbuf, sizeof(pbuf), "/system_tmp/%s.PID", header->titleID);

  uint8_t *elf = get_elf_header_address(buf);

  pid_t pid = -1;
  int f = open(pbuf, O_RDONLY);
  if (f >= 0)
  {
    char t[32];
    int r = read(f, t, sizeof(t) - 1);
    close(f);
    if (r > 0)
    {
      t[r] = 0;
      pid = atoi(t);
    }
  }

  if (pid > 0)
  {
    char name[32];
    if (sceKernelGetProcessName(pid, name) < 0)
    {
      printf("Stale plugin PID file detected for %s, removing\n", header->titleID);
      unlink(pbuf);
      pid = -1;
    }
  }

  printf("seeing if plugin is running\n");
  if (pid > 0)
  {
    printf("killing pid %d\n", pid);
    if (kill(pid, SIGKILL))
      perror("kill");
    unlink(pbuf);
  }

  if (strcmp(header->titleID, "EORR37000") == 0)
  {
    notify("The Error disabler plugin is no longer required and has been auto deleted.");
    unlink(path);
    free(buf), buf = NULL;
    return true;
  }

  printf("loading plugin %s\n", path);
  if (fw_code >= 0x0300) {
    bool sent = send_embedded_elf_to_elfldr(filename, elf,
                                            st.st_size - sizeof(CustomPluginHeader));
    free(buf);
    return sent;
  }
  pid = elfldr_spawn("/", sock.fd, elf, header->titleID);
  if (pid >= 0)
    printf("  Launched!\n");
  else
    printf("  Already Running!\n");

  f = open(pbuf, O_WRONLY | O_CREAT | O_TRUNC, 0666);
  if (f >= 0)
  {
    if (pid >= 0)
    {
      char t[32];
      int l = snprintf(t, sizeof(t), "%d", pid);
      write(f, t, l);
    }
    else
    {
      unlink(pbuf);
    }
    close(f);
  }

  free(buf), buf = NULL;

  return true;
}

/*=================== LOAD PLUGINS =========================*/
char **find_plugin_files() {
  const char *base_dirs[] = {
    // Plugin directories
    "/mnt/usb0/etahen/plugins", "/mnt/usb0/etaHEN/plugins",
    "/mnt/usb1/etahen/plugins", "/mnt/usb2/etahen/plugins",
    "/mnt/usb3/etahen/plugins", "/data/etaHEN/plugins",
    "/data/etahen/plugins", "/user/data/etaHEN/plugins",
    "/user/data/etahen/plugins",
    
    // Payload directories
    "/mnt/usb0/etahen/payloads", "/mnt/usb0/etaHEN/payloads",
    "/mnt/usb1/etahen/payloads", "/mnt/usb2/etahen/payloads",
    "/mnt/usb3/etahen/payloads", "/data/etaHEN/payloads",
    "/data/etahen/payloads", "/user/data/etaHEN/payloads",
    "/user/data/etahen/payloads"
};

  int base_dirs_count = sizeof(base_dirs) / sizeof(base_dirs[0]);

  char **plugin_paths = NULL;
  char full_path[255];
  char auto_start_path[255];
  plugin_count = 0;
  loaded_filenames = (char **)malloc(255 * sizeof(char *));

  for (int i = 0; i < base_dirs_count; i++) {
    DIR *dir = opendir(base_dirs[i]);
    if (dir) {
      struct dirent *entry;
      while ((entry = readdir(dir)) != NULL) {
        (void)memset(full_path, 0, sizeof(full_path));
        snprintf(full_path, sizeof(full_path), "%s/%s", base_dirs[i],
                 entry->d_name);
        bool regular_file = entry->d_type == DT_REG;
        if (entry->d_type == DT_UNKNOWN) {
          struct stat entry_stat;
          regular_file = stat(full_path, &entry_stat) == 0 &&
                         S_ISREG(entry_stat.st_mode);
        }
        if (regular_file) {
          const char *ext = strrchr(entry->d_name, '.');
          if (ext && (strcmp(ext, ".plugin") == 0 || strcmp(ext, ".elf") == 0)) {
            bool skip = false;
            snprintf(auto_start_path, sizeof(auto_start_path),
                     "%s/%s.auto_start", base_dirs[i], entry->d_name);

            if (!if_exists(auto_start_path)) {
              printf("skipping auto start for plugin: %s\n", full_path);
              continue;
            }

            for (int j = 0; j < plugin_count; j++) {
              if (strcmp(loaded_filenames[j], entry->d_name) == 0) {
                skip = true;
                // Only print the message for /data/etaHEN/plugins/elfldr.plugin
                // as per specific requirement
                if ((strcmp(base_dirs[i], "/data/etaHEN/plugins") == 0) || (strcmp(entry->d_name, "/data/etaHEN/payloads") == 0)) {
                  printf("skipping duplicate plugin: %s | already loaded: %s\n",
                         full_path, loaded_filenames[j]);
                }
                break;
              }
            }
            if (skip)
              continue;

            // Add to array
            plugin_paths = (char **)realloc(plugin_paths, (plugin_count + 1) *
                                                              sizeof(char *));
            plugin_paths[plugin_count] = strdup(full_path);

            // Copy filename to loaded_filenames
            loaded_filenames[plugin_count] =
                strdup(entry->d_name); // Use strdup for simplicity
            plugin_count++;
          }
        }
      }
      closedir(dir);
    }
  }

  return plugin_paths;
}
void free_plugin_files(char **plugin_files) {
  // Free memory for loaded_filenames
  for (int i = 0; i < plugin_count; i++) {
    free(loaded_filenames[i]);
  }
  free(loaded_filenames);

  for (int i = 0; i < plugin_count; i++) {
    free((void *)plugin_files[i]);
  }
  free((void *)plugin_files);
}

bool Byepervisor();
bool sceKernelIsTestKit() {
  uint8_t s_PsId[16] = {0};

  size_t v2 = 16;
  if (sysctlbyname("machdep.openpsid_for_sys", &s_PsId, &v2, 0, 0) < 0) {
    printf("sceKernelGetOpenPsIdForSystem failed\n");
    return true;
  }

  char psid_buf[255] = {0};

  for (int i = 0; i < 16; i++) {
    snprintf(psid_buf + strlen(psid_buf), 255 - strlen(psid_buf), "%02x",
             s_PsId[i]);
  }

  const char *whitelisted_psids[] = {
      "b345df7d4c77618d40f19a90e438ad87",
      "ab535275b7196e7e7d43f4f9e7806724",
      "d376c7780b960e5182d326ba3aa2d7a3",
      "a8d89ad976b5cb912837ad29b0cc4610",
      "177e09480b40816a1caca5151565daa5",
           

  };

#if 0
  printf("PSID: %s\n", psid_buf);
  char buff[300];
  snprintf(buff, sizeof buff, "PSID: %s", psid_buf);
  notify(buff);
#endif

  for (int i = 0; i < sizeof(whitelisted_psids) / sizeof(whitelisted_psids[0]);
       i++) {
    if (strcmp(psid_buf, whitelisted_psids[i]) == 0) {
      // printf("PSID (%s) whitelisted\n", psid_buf);
      return false; // report not testkit if is whitelisted
    }
  }

  // printf("PSID (%s) Not whitelisted\n", psid_buf);
  return if_exists("/system/priv/lib/libSceDeci5Ttyp.sprx");
}
#define PUBLIC_TEST 0
#define EXPIRE_YEAR 2026
#define EXPIRE_MONTH 1
#define EXPIRE_DAY 1


bool isPastBetaDate(int year, int month, int day);

static bool is_supported_etaHEN_firmware(uint32_t fw_code) {
    // Keep this list aligned with libhijacker/source/offsets.cpp. Exact-match
    // gating prevents a neighbouring firmware from inheriting another build's
    // kernel addresses.
    switch (fw_code) {
        case 0x0100: case 0x0101: case 0x0102: case 0x0105:
        case 0x0110: case 0x0111: case 0x0112: case 0x0113: case 0x0114:
        case 0x0200: case 0x0220: case 0x0225: case 0x0226:
        case 0x0230: case 0x0250: case 0x0270:
        case 0x0300: case 0x0310: case 0x0320: case 0x0321:
        case 0x0400: case 0x0402: case 0x0403: case 0x0450: case 0x0451:
        case 0x0500: case 0x0502: case 0x0510: case 0x0550:
        case 0x0600: case 0x0602: case 0x0650:
        case 0x0700: case 0x0701: case 0x0720: case 0x0740: case 0x0760: case 0x0761:
        case 0x0800: case 0x0820: case 0x0840: case 0x0860:
        case 0x0900: case 0x0905: case 0x0920: case 0x0940: case 0x0960:
        case 0x1000: case 0x1001: case 0x1020: case 0x1040: case 0x1060:
        case 0x1100: case 0x1120: case 0x1160:
        case 0x1200: case 0x1202: case 0x1220: case 0x1240: case 0x1260: case 0x1270:
        case 0x1300: case 0x1320: case 0x1340: case 0x1342: case 0x1360:
        case 0x1400: case 0x1410: case 0x1420: case 0x1422:
        case 0x1423: case 0x1440: case 0x1442:
            return true;
        default:
            return false;
    }
}

int main(void) {
  // ptrace(PT_ATTACH, pid, 0, 0);
  /// clearFramePointer();
  int pid = -1;

#if BETA == 1
  char out[1024];
#endif

  signal(SIGCHLD, SIG_IGN);

  OrbisKernelSwVersion sys_ver = {};
  int version_result = sceKernelGetProsperoSystemSwVersion(&sys_ver);
  if (version_result < 0 || sys_ver.version == 0) {
      notify("Unable to detect PS5 firmware; refusing to start etaHEN.");
      klog_puts("Firmware detection failed; startup stopped before kernel-facing work.");
      return -1;
  }

  const uint32_t fw_code = sys_ver.version >> 16;
  if (!is_supported_etaHEN_firmware(fw_code)) {
      notify("Unsupported PS5 firmware profile: 0x%04X. etaHEN startup stopped.", fw_code);
      klog_printf("Unsupported firmware profile 0x%04X; no etaHEN offsets will be used.\\n", fw_code);
      return -1;
  }
  klog_printf("Verified PS5 firmware %s (profile 0x%04X).\\n",
              sys_ver.version_str, fw_code);

  klog_puts("Jailbreaking the boostrapper ...");
  // launch socksrv.elf in a new processes
  if (elfldr_raise_privileges(getpid())) {
    notify("Unable to raise privileges");
    return -1;
  }

#if BETA == 1
  printf("Get_code %d", GetDecryptedConsoleCode(
                            &out[0])); // ignore return value because we need to
                                       // call is_console_whitelisted anyway
  bool is_whitelisted = is_console_whitelisted(
      &buffer[0], &out[0]); // gets PSID if its not whitelisted too
#endif

#if BETA == 1 || PUBLIC_TEST == 1
  if (isPastBetaDate(EXPIRE_YEAR, EXPIRE_MONTH, EXPIRE_DAY)) {
    notify("This etaHEN Beta version expired on %d-%d-%d", EXPIRE_YEAR,
           EXPIRE_MONTH, EXPIRE_DAY);
    return -1;
    raise(SIGSEGV);
  }
#endif

#if 0
  if (sceKernelIsTestKit()) {
    notify("support dropped for testkits if you donated to my ko-fi and are NOT andrew send me a message");
    return 0;
  }
#endif


  klog_printf("   Success!\n");
  if(if_exists("/data/I_want_logging_for_etahen")){
      klog_printf("Redirecting stdout and stderr to logger ...");
     if(initStdout() >= 0)
         klog_puts("   Success!");
     else
         klog_puts("   Failed!");
      
  }


  
  #if BETA == 1 
  if (!is_whitelisted) {
    notify("This console is NOT approved to use this etaHEN beta version\n\nIf "
           "you are not yet approved send LM the pending_approval.bin file "
           "from your USB for the etaHEN_approval.bin");
    int fd = open("/mnt/usb0/pending_approval.bin", O_CREAT | O_TRUNC | O_RDWR,
                  0777);
    if (fd < 0) {
      fd = open("/mnt/usb1/pending_approval.bin", O_CREAT | O_TRUNC | O_RDWR,
                0777);
      if (fd < 0) {
        fd = open("/mnt/usb2/pending_approval.bin", O_CREAT | O_TRUNC | O_RDWR,
                  0777);
      }

    if (fd >= 0) {
      write(fd, buffer, strlen(buffer));
      close(fd);
    } else {
      notify("No USB Found to save pending_approval.bin\n\nInsert a EXFAT USB "
             "then re-run this payload");
    }

    return -1;
    raise(SIGSEGV);
  }
  #endif


  if (sys_ver.version < 0x3000000 && !sceKernelIsGenuineDevKit()) {
    klog_printf("FW %s version has Byepervisor available, sstarting....\n", sys_ver.version_str);
    if (!Byepervisor()) {
      printf("Byepervisor failed or is resume_nedded");
      return 0;
    }
  }

  klog_puts("============== Spawner (Bootstrapper) Started =================");

  mkdir("/data/etaHEN", 0777);
  mkdir("/data/etaHEN/plugins", 0777);
  mkdir("/data/etaHEN/payloads", 0777);
  mkdir("/data/etaHEN/daemons", 0777);
  mkdir("/data/etaHEN/assets", 0777);
  mkdir("/data/etaHEN/games", 0777);

  klog_printf("Registering signal handler ...");
  fault_handler_init(cleanup);
  klog_printf("   Success!\n");

  klog_printf("Remounting system partitions ...");
  if (!remount("/dev/ssd0.system_ex", "/system_ex")) {
    perror("failed to mount /system_ex\nif you see this reboot");
    notify("failed to mount /system_ex\nif you see this reboot");
    return -1;
  }
  if (!remount("/dev/ssd0.system", "/system")) {
    perror("failed to mount /system_\nif you see this reboot");
    notify("failed to mount /system\nif you see this reboot");
    return -1;
  }
  klog_printf("   Success!\n");

  klog_printf("Writing embedded assets ...");
  write_embedded_assets();
  klog_printf("   Written!\n");

	sceNotificationSend(0xFE, true, &json_payload[0]);

  klog_printf("Unmounting /update forcefully ...");
  // block updates
  unlink("/update/PS5UPDATE.PUP");
  unlink("/update/PS5UPDATE.PUP.net.temp");
  // unlink("/update/PS4UPDATE.PUP.md5");
  if ((int)unmount("/update", 0x80000LL) < 0) {
    unmount("/update", 0);
  }

  klog_puts("   Success!");

#if 1
  // On 3.00+, etaHEN requires the bundled kstuff-ng. Ignore legacy
  // no_kstuff markers and external /data/etaHEN/kstuff.elf overrides: they
  // can silently select a different build or leave required kernel hooks out.
  if (fw_code >= 0x0300) {
      if (if_exists("/mnt/usb0/no_kstuff") || if_exists("/data/etaHEN/no_kstuff")) {
          klog_puts("Ignoring legacy no_kstuff marker; this release requires bundled kstuff-ng.");
      }

      if (unlink(ETAHEN_KSTUFF_STATUS_PATH) < 0 && errno != ENOENT) {
          notify("Unable to clear old kstuff-ng startup status (%d).", errno);
          klog_printf("Cannot clear stale kstuff status: %d\\n", errno);
          return -1;
      }
      embedded_kstuff kstuff = {};
      if (!select_embedded_kstuff(fw_code, &kstuff)) {
          notify("The embedded kstuff-ng ELF is missing or invalid.");
          klog_puts("Embedded kstuff-ng failed ELF validation; startup stopped.");
          return -1;
      }

      if (kstuff_mprotect_available()) {
          notify("A kstuff instance is already active. Reboot before loading etaHEN-NG.");
          klog_puts("A kstuff instance is already active; refusing to load another copy.");
          return -1;
      }

      notify("Starting bundled kstuff-ng %s for firmware 0x%04X...", kstuff.variant, fw_code);
      if (!send_embedded_elf_to_elfldr("kstuff-ng", kstuff.address, kstuff.size)) {
          notify("Unable to send bundled kstuff-ng to elfldr on port 9021.");
          klog_printf("Sending embedded kstuff-ng through elfldr:9021 failed (errno=%d)\\n", errno);
          return -1;
      }

      if (!wait_for_embedded_kstuff(fw_code, false)) {
          klog_puts("kstuff-ng did not reach READY; etaHEN services will not be started.");
          return -1;
      }

      klog_printf("kstuff-ng READY for firmware 0x%04X; proceeding with etaHEN services.\\n",
                  fw_code);
  }
#endif

  klog_printf("Starting Utility etaHEN services ...");

  while ((pid = find_pid("etaHEN")) > 0) {
   // printf("killing pid %d\n", pid);
    if (kill(pid, SIGKILL)) {
      perror("kill");
    }
  }

  if (!send_embedded_elf_to_elfldr("etaHEN utility", util_start, util_size)) {
    klog_printf("failed to send utility daemon through elfldr:9021\\n");
    notify("failed to launch the etaHEN utility daemon");
    return -2;
  }
  pid = wait_for_process("etaHEN Utility");
  if (pid <= 1) {
    klog_printf("utility daemon process did not appear after elfldr:9021 launch\\n");
    notify("failed to launch the etaHEN utility daemon");
    return -2;
  }
  klog_printf("  Utility daemon launched (pid=%d).\\n", pid);

  // Preserve the utility ELF for the daemon's restart path.
  int util_fd = open("/data/etaHEN/daemons/util.elf", O_WRONLY | O_CREAT | O_TRUNC, 0777);
  if (util_fd == -1) {
    perror("open failed");
    return -1337;
  }
  if (write(util_fd, util_start, util_size) == -1) {
    perror("write failed");
  }
  close(util_fd);

  // Clear any marker left by an earlier launch before the new daemon can
  // publish the result of its own Toolbox startup attempt.
  if (unlink(ETAHEN_AUTOLOAD_READY_PATH) < 0 && errno != ENOENT) {
    klog_printf("Cannot clear stale autoload marker (errno=%d).\n", errno);
    return -2;
  }
  klog_printf("Starting the main etaHEN daemon ...");

  if (!send_embedded_elf_to_elfldr("etaHEN daemon", daemon_start, daemon_size)) {
    klog_printf("failed to send main daemon through elfldr:9021\\n");
    notify("failed to launch the main etaHEN daemon");
    return -2;
  }
  pid = wait_for_process("etaHEN Daemon");
  if (pid <= 1) {
    klog_printf("main daemon process did not appear after elfldr:9021 launch\\n");
    notify("failed to launch the main etaHEN daemon");
    return -2;
  }
  klog_printf("  Main daemon launched (pid=%d).\\n", pid);

  if (!wait_for_autoload_ready(pid)) {
    notify("etaHEN Toolbox startup did not finish; skipping payload autoload.");
    return -2;
  }
  if (fw_code >= 0x0300 && !wait_for_embedded_kstuff(fw_code, true)) {
    klog_puts("kstuff-ng FPKG installation is not ready; skipping payload autoload.");
    return -2;
  }
  klog_puts("Toolbox startup complete; starting payload autoload after kstuff FPKG readiness check.");

  // return 0;

  char **plugin_paths = find_plugin_files();
  if (plugin_paths && plugin_count > 0) {
    int loaded_plugins = 0;
    // First, load all plugins except elfldr.plugin
    for (int i = 0; i < plugin_count; i++) {
      // Skip loading elfldr.plugin in this loop
      if (strstr(plugin_paths[i], "elfldr") == 0) {
          klog_printf("Loading plugin: %s\n", plugin_paths[i]);
        if (!load_plugin(plugin_paths[i], loaded_filenames[i], fw_code)) {
          snprintf(buff, sizeof(buff),
                   "[etaHEN] Failed to load plugin!\nPath: %s",
                   plugin_paths[i]);
          notify(buff);
          klog_puts("FAILED!");
          continue;
        }

        klog_puts("Loaded!");
        loaded_plugins++;
      }
    }
    //(void)memset(buff, 0, sizeof(buff));
    // snprintf(buff, sizeof(buff), "Successfully loaded %d plugins",
    // loaded_plugins); notify(buff);
    klog_printf("Successfully loaded %d plugins\n", loaded_plugins);
    free_plugin_files(plugin_paths);
  }
  // raise(SIGKILL, getpid());
  // sceSystemServiceLoadExec("exit", NULL);
  klog_puts("============== Spawner (Bootstrapper) Finished =================");

  return 0;
}
