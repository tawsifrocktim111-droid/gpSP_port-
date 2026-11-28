#ifndef FILE_STREAM_COMPAT_H
#define FILE_STREAM_COMPAT_H

#include <stdio.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef FILE RFILE;

#define RETRO_VFS_FILE_ACCESS_READ 1
#define RETRO_VFS_FILE_ACCESS_WRITE 2
#define RETRO_VFS_FILE_ACCESS_READ_WRITE 3
#define RETRO_VFS_FILE_ACCESS_HINT_NONE 0

static inline RFILE *filestream_open(const char *path, unsigned mode, unsigned hint) {
	const char *m = "rb";
	(void)hint;
	if (mode == RETRO_VFS_FILE_ACCESS_WRITE) m = "wb";
	else if (mode == RETRO_VFS_FILE_ACCESS_READ_WRITE) m = "rb+";
	return fopen(path, m);
}

static inline int filestream_close(RFILE *stream) { return fclose(stream); }
static inline int64_t filestream_read(RFILE *stream, void *data, uint64_t len) { return (int64_t)fread(data, 1, (size_t)len, stream); }
static inline int64_t filestream_write(RFILE *stream, const void *data, uint64_t len) { return (int64_t)fwrite(data, 1, (size_t)len, stream); }
static inline int filestream_seek(RFILE *stream, int64_t offset, int whence) { return fseek(stream, (long)offset, whence); }
static inline int64_t filestream_tell(RFILE *stream) { return (int64_t)ftell(stream); }
static inline int filestream_eof(RFILE *stream) { return feof(stream); }
static inline int64_t filestream_get_size(RFILE *stream) {
	long pos, size;
	if (!stream) return -1;
	pos = ftell(stream);
	if (pos < 0) return -1;
	if (fseek(stream, 0, SEEK_END)) return -1;
	size = ftell(stream);
	if (fseek(stream, pos, SEEK_SET)) return -1;
	return (int64_t)size;
}

#ifdef __cplusplus
}
#endif

#endif
