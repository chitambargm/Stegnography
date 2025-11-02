#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "decode.h"
#include "types.h"
#include "common.h"

// Read and validate decode arguments
Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo)
{
    // Check if the third arguement (argv[2]) contains ".bmp" extension
    // strstr finds the first occurance of "." in argv[2] and compares it with ".bmp"
    if (strcmp(strstr(argv[2], "."), ".bmp") == 0)
    { 
        //if it is a bmp file , then assign it to s_src_image_fname 
        decInfo->d_src_image_fname = argv[2];
    }
    else
    {
        // if the file is not bmp , return failure
        return e_failure;
    }
    // check if the fourth arguement (secret file name) is provided
    if (argv[3] != NULL)
    {
        // if provided use it as the output decoded file name
        decInfo->d_secret_fname = argv[3];
    }
    else
    {
        // if not provided default it decode.txt
        decInfo->d_secret_fname = "decode.txt";
    }

    return e_success;
}

// Open files for decoding
Status open_files_dec(DecodeInfo *decInfo)
{
    // open the source image bmp file in read mode
    decInfo->fptr_d_src_image = fopen(decInfo->d_src_image_fname, "r");
    if (decInfo->fptr_d_src_image == NULL)
    {
        //print the error if file can't opened
        perror("fopen");
        fprintf(stderr, "Unable to open file %s\n", decInfo->d_src_image_fname);
        return e_failure;
    }

    //open the output text file in write mode
    decInfo->fptr_d_secret = fopen(decInfo->d_secret_fname, "w");
    if (decInfo->fptr_d_secret == NULL)
    {
        // print error if file can't be opened
        perror("fopen");
        fprintf(stderr, "Unable to open file %s\n", decInfo->d_secret_fname);
        return e_failure;
    }

    return e_success;
}

Status skip_bmp_header(DecodeInfo *decInfo)
{
    // Move the file pointer ahead by 54 bytes to skip the BMP header
    if (fseek(decInfo->fptr_d_src_image, 54, SEEK_SET) != 0)
    {
        // fseek failed (possible reasons: invalid file, file too small, etc.)
        return e_failure;
    }

    // Successfully skipped BMP header
    return e_success;
}


// Decode a byte from 8 LSBs
Status decode_byte_from_lsb(char *data, char *image_buffer)
{
    // Initialize the output byte to zero
    *data = 0;

    // Loop through 8 bytes of image data
    for (int i = 0; i < 8; i++)
    {
        // Shift previously collected bits left by 1 to make space for the next bit
        // Extract the LSB of the current image byte and combine it into the result byte
        *data = (*data << 1) | (image_buffer[i] & 0x01);
    }

    // Successfully decoded one byte from LSBs
    return e_success;
}

// Decode int from 32 LSBs
Status decode_int_from_lsb(char *buffer, int *data)
{
    // Initialize the output integer to zero
    *data = 0;

    // Loop through 32 bytes of image data
    for (int i = 0; i < 32; i++)
    {
        // Shift previously collected bits left by 1 to make space for the next bit
        // Extract the LSB of the current image byte and combine it into the result integer
        *data = (*data << 1) | (buffer[i] & 0x01);
    }

    // Successfully decoded a 32-bit integer from LSBs
    return e_success;
}



// Decode magic string
Status decode_magic_string(DecodeInfo *decInfo)
{
    char buffer[8], ch;
    
    // Allocate buffer to store the decoded magic string (same length as MAGIC_STRING)
    char magic_buf[strlen(MAGIC_STRING) + 1];

    // Loop through each character of the MAGIC_STRING
    for (int i = 0; i < strlen(MAGIC_STRING); i++)
    {
        // Read 8 bytes from the image, each will contribute 1 LSB bit
        fread(buffer, 1, 8, decInfo->fptr_d_src_image);

        // Decode 1 character from the 8 LSBs
        decode_byte_from_lsb(&ch, buffer);

        // Store the decoded character in magic_buf
        magic_buf[i] = ch;
    }

    // Null-terminate the decoded string
    magic_buf[strlen(MAGIC_STRING)] = '\0';

    // Print the decoded magic string for verification
    printf("Decoded magic string: %s\n", magic_buf);

    // Compare the decoded string with the expected MAGIC_STRING
    if (strcmp(magic_buf, MAGIC_STRING) == 0)
    {
        // Match found - decoding is successful
        return e_success;
    }
    else
    {
        // Mismatch - image likely doesn't contain valid encoded data
        return e_failure;
    }
}


// Decode secret file extension size
Status decode_secret_file_extn_size(int *size, FILE *fptr_d_src_image)
{
    char buffer[32];

    // Read 32 bytes from the image — each byte contributes 1 bit
    fread(buffer, 1, 32, fptr_d_src_image);

    // Decode a 32-bit integer from the 32 LSBs of the buffer
    decode_int_from_lsb(buffer, size);

    // Return success after decoding
    return e_success;
}

// Decode secret file extension
Status decode_secret_file_extn(DecodeInfo *decInfo)
{
    char buffer[8], ch;

    // Allocate memory for the extension string (+1 for null terminator)
    decInfo->d_extn_secret_file = malloc(decInfo->extn_size + 1);

    // Check if memory allocation was successful
    if (decInfo->d_extn_secret_file == NULL)
    {
        printf("Memory allocation failed for extension\n");
        return e_failure;
    }

    // Decode each character of the extension from 8 bytes (1 LSB per byte)
    for (int i = 0; i < decInfo->extn_size; i++)
    {
        // Read 8 bytes from image to extract 1 character
        fread(buffer, 1, 8, decInfo->fptr_d_src_image);

        // Decode a character from the 8 LSBs
        decode_byte_from_lsb(&ch, buffer);

        // Store the character in the extension string
        decInfo->d_extn_secret_file[i] = ch;
    }

    // Null-terminate the decoded extension string
    decInfo->d_extn_secret_file[decInfo->extn_size] = '\0';

    return e_success;
}
// Decode secret file size
Status decode_secret_file_size(int *file_size, FILE *fptr_d_src_image)
{
    char buffer[32];

    // Read 32 bytes from the image file
    // Each byte contributes its least significant bit to form a 32-bit integer
    fread(buffer, 1, 32, fptr_d_src_image);

    // Decode a 32-bit integer (file size) from the LSBs of the 32 bytes
    decode_int_from_lsb(buffer, file_size);

    // Successfully decoded the secret file size
    return e_success;
}

// Decode secret file data
Status decode_secret_file_data(DecodeInfo *decInfo)
{
    char buffer[8], ch;

    // Loop through each byte of the secret file
    for (int i = 0; i < decInfo->size_secret_file; i++)
    {
        // Read 8 bytes from the image file
        fread(buffer, 1, 8, decInfo->fptr_d_src_image);

        // Decode a single character from the 8 LSBs
        decode_byte_from_lsb(&ch, buffer);

        // Write the decoded character to the secret output file
        fputc(ch, decInfo->fptr_d_secret);
    }

    // All secret file data successfully decoded
    return e_success;
}

// Perform decoding
Status do_decoding(DecodeInfo *decInfo)
{
    // Step 1: Open required files (stego image and output file)
    if (open_files_dec(decInfo) != e_success)
    {
        printf("Opening files failed.\n");
        return e_failure;
    }
    else
    {
        printf("INFO : Files opened successfully.\n");
        printf("INFO : Done\n");
    }

    // Step 2: Skip the BMP header (first 54 bytes)
    if (skip_bmp_header(decInfo) != e_success)
    {
        printf("Skipping BMP header failed.\n");
        return e_failure;
    }
    else
    {
        printf("INFO : Skipped BMP header successfully.\n");
        printf("INFO : Done\n");
    }

    // Step 3: Decode the magic string to validate embedded data
    if (decode_magic_string(decInfo) != e_success)
    {
        printf("Magic string decoding failed.\n");
        return e_failure;
    }
    else
    {
        printf("INFO : Magic string decoded successfully.\n");
        printf("INFO : Done\n");
    }

    // Step 4: Decode the size of the file extension
    if (decode_secret_file_extn_size(&decInfo->extn_size, decInfo->fptr_d_src_image) != e_success)
    {
        printf("Extension size decoding failed.\n");
        return e_failure;
    }
    else
    {
        printf("INFO : Extension size decoded successfully.\n");
        printf("INFO : Done\n");
    }

    // Step 5: Decode the actual file extension string
    if (decode_secret_file_extn(decInfo) != e_success)
    {
        printf("File extension decoding failed.\n");
        return e_failure;
    }
    else
    {
        printf("INFO : File extension: %s\n", decInfo->d_extn_secret_file);
        printf("INFO : Done\n");
    }

    // Step 6: Decode the size of the secret file
    if (decode_secret_file_size(&decInfo->size_secret_file, decInfo->fptr_d_src_image) != e_success)
    {
        printf("Secret file size decoding failed.\n");
        return e_failure;
    }
    else
    {
        printf("INFO : Secret file size decoded successfully.\n");
        printf("INFO : Done\n");
    }

    // Step 7: Decode the actual secret file data and write to output
    if (decode_secret_file_data(decInfo) != e_success)
    {
        printf("Secret file data decoding failed.\n");
        return e_failure;
    }
    else
    {
        printf("INFO : Secret file data decoded successfully.\n");
        printf("INFO : Done\n");
    }

    // All decoding steps completed successfully
    return e_success;
}