#ifndef DECODE_H
#define DECODE_H

#include "types.h" // Contains Status enum (e_success, e_failure)

#define MAX_SECRET_BUF_SIZE 1
#define MAX_IMAGE_BUF_SIZE (MAX_SECRET_BUF_SIZE * 8)
#define MAGIC_STRING "#*"

// Structure to hold decoding information
typedef struct _DecodeInfo
{
    /* Source stego image info */
    char *d_src_image_fname;
    FILE *fptr_d_src_image;

    /* Decoded secret file info */
    char *d_secret_fname;
    FILE *fptr_d_secret;

    /* Secret file metadata */
    int extn_size;
    char *d_extn_secret_file;
    int size_secret_file;
} DecodeInfo;

/* Function Prototypes */
// Validates and extracts decode arguments from command line 
Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo);

// Opens the source stego image file and prepares the destination file to write the decoded secret
Status open_files_dec(DecodeInfo *decInfo);

// Skips the 54-byte BMP header in the image file 
Status skip_bmp_header(DecodeInfo *decInfo);

// Main function to perform full decoding workflow 
Status do_decoding(DecodeInfo *decInfo);

// Decodes and verifies the magic string from the image to ensure hidden data is present
Status decode_magic_string(DecodeInfo *decInfo);

// Extracts a single byte from 8 image bytes using LSBs
Status decode_byte_from_lsb(char *data, char *image_buffer);

// Extracts a 32-bit integer from 32 image bytes using LSBs
Status decode_int_from_lsb(char *buffer, int *data);

// Decodes the size of the secret file's extension
Status decode_secret_file_extn_size(int *size, FILE *fptr_d_src_image);

// Decodes the actual file extension string using the size obtained earlier
Status decode_secret_file_extn(DecodeInfo *decInfo);

// Decodes the size (in bytes) of the hidden secret file
Status decode_secret_file_size(int *file_size, FILE *fptr_d_src_image);

// Decodes the actual content of the secret file and writes it to output
Status decode_secret_file_data(DecodeInfo *decInfo);

#endif
