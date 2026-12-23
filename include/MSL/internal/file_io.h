#ifndef MSL_FILE_IO_H
#define MSL_FILE_IO_H
#include <types.h>
#ifdef __cplusplus
extern "C" {
#endif

#define EOF -1

#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2

// Names of the enumerators and members below are guesses from their use
enum __file_kinds {
    __closed_file,
    __disk_file,
    __console_file,
    __unavailable_file
};

enum __io_modes {
    __read = 1 << 0,
    __write = 1 << 1,
    __append = 1 << 2
};

enum __buffer_modes {
    __unbuffered,
    __line_buffered,
    __fully_buffered
};

enum __file_orientation {
    __unoriented,
    __char_oriented,
    __wide_oriented
};

enum __io_states {
    __neutral,
    __writing,
    __reading,
    __rereading
};

typedef struct __file_modes {
    unsigned int open_mode : 2;
    unsigned int io_mode : 3;
    unsigned int buffer_mode : 2;
    unsigned int file_kind : 3;
    unsigned int file_orientation : 2;
    unsigned int binary_io : 1;
} __file_modes;

typedef struct __file_state {
    unsigned int io_state : 3;
    unsigned int free_buffer : 1;
    u8 eof;   // at 0x1
    u8 error; // at 0x2
} __file_state;

typedef int (*__pos_proc)(u32 handle, u32* position, int mode, void* ref);
typedef int (*__io_proc)(u32 handle, char* buffer, size_t* count, void* ref);
typedef int (*__close_proc)(u32 handle);

typedef struct FILE {
    u32 handle;                    // at 0x0
    __file_modes mode;             // at 0x4
    __file_state state;            // at 0x8
    u8 is_dynamically_allocated;   // at 0xC
    char UNK_0xD[0x18 - 0xD];
    u32 position;             // at 0x18
    char* buffer;             // at 0x1C
    u32 buffer_size;          // at 0x20
    char* buffer_ptr;         // at 0x24
    u32 buffer_len;           // at 0x28
    u32 buffer_alignment;     // at 0x2C
    u32 saved_buffer_len;     // at 0x30
    u32 buffer_pos;           // at 0x34
    __pos_proc position_proc; // at 0x38
    __io_proc read_proc;      // at 0x3C
    __io_proc write_proc;     // at 0x40
    __close_proc close_proc;  // at 0x44
    void* ref_con;            // at 0x48
    struct FILE* next_file;   // at 0x4C
} FILE;

int fclose(FILE*);
int fflush(FILE*);

#ifdef __cplusplus
}
#endif
#endif
