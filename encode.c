#include <stdio.h>
#include "encode.h"
#include "types.h"
#include <string.h>
#include "encode.h"
#include "types.h"
#include <string.h>
#include "common.h"


/* Function Definitions */
/* Get image size
 * Input: Image file ptr
 * Output: width * height * bytes per pixel (3 in our case)
 * Description: In BMP Image, width is stored in offset 18,
 * and height after that. size is 4 bytes
 */
uint get_image_size_for_bmp(FILE *fptr_image)
{
    uint width, height;
    // Seek to 18th byte
    fseek(fptr_image, 18, SEEK_SET);

    // Read the width (an int)
    fread(&width, sizeof(int), 1, fptr_image);
    printf("width = %u\n", width);

    // Read the height (an int)
    fread(&height, sizeof(int), 1, fptr_image);
    printf("height = %u\n", height);

    // Return image capacity
    return width * height * 3;
}

/* 
 * Get File pointers for i/p and o/p files
 * Inputs: Src Image file, Secret file and
 * Stego Image file
 * Output: FILE pointer for above files
 * Return Value: e_success or e_failure, on file errors
 */
Status open_files(EncodeInfo *encInfo)
{
    // Src Image file
    encInfo->fptr_src_image = fopen(encInfo->src_image_fname, "r");
    // Do Error handling
    if (encInfo->fptr_src_image == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->src_image_fname);

        return e_failure;
    }

    // Secret file
    encInfo->fptr_secret = fopen(encInfo->secret_fname, "r");
    // Do Error handling
    if (encInfo->fptr_secret == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->secret_fname);

        return e_failure;
    }

    // Stego Image file
    encInfo->fptr_stego_image = fopen(encInfo->stego_image_fname, "w");
    // Do Error handling
    if (encInfo->fptr_stego_image == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->stego_image_fname);

        return e_failure;
    }

    // No failure return e_success
    return e_success;
}

// Function definition for read and validate encode args
Status read_and_validate_encode_args(char *argv[], EncodeInfo *encInfo)
{
    // If condition to check argv[2] is .bmp or not 
    if (strcmp(strstr(argv[2], "."), ".bmp") == 0)
    {
        encInfo->src_image_fname = argv[2];
    }
    else
    {
        return e_failure;
    }
    
    char *temp = strstr(argv[3], ".");
    strcpy(encInfo->extn_secret_file, temp);
    //Check the Secret FIle extension( .txt/ .sh/ .c)
    if (strcmp(temp, ".txt") == 0)
    {
        encInfo->secret_fname = argv[3];
    }
    else if (strcmp(temp, ".sh") == 0)
    {
        encInfo->secret_fname = argv[3];
    }
    else if (strcmp(temp, ".c") == 0)
    {
        encInfo->secret_fname = argv[3];
    }
    else
    {
        return e_failure;
    }
    
    if (argv[4] != NULL)
    {
        encInfo->stego_image_fname = argv[4];
    }
    else
    {
        encInfo->stego_image_fname = "stego.bmp";
    }
    return e_success;
}


// Function definition for check capacity
Status check_capacity(EncodeInfo *encInfo)
{
    encInfo->image_capacity = get_image_size_for_bmp(encInfo->fptr_src_image);
    encInfo->size_secret_file = get_file_size(encInfo->fptr_secret);
    if (encInfo->image_capacity > ((strlen(MAGIC_STRING) + 4 + 4 + 4 + encInfo->size_secret_file) * 8))
    {
        return e_success;
    }
    else
    {
        return e_failure;
    }
}
 
// Function definition for getting file size 
long get_file_size(FILE *fptr)
{
    fseek(fptr, 0, SEEK_END);
    return ftell(fptr);
}

// Function definition for copying 1st 54 bytes header file
Status copy_bmp_header(FILE *fptr_src_image, FILE *fptr_dest_image)
{
    char str[54];

    // Setting pointer to point to 0th position 
    fseek(fptr_src_image, 0, SEEK_SET);

    // Reading 54 bytes from beautiful.bmp
    fread(str, 54, 1, fptr_src_image);

    // Writing 54 bytes to str
    fwrite(str, 54, 1, fptr_dest_image);
    return e_success;
}

// Function definition for encoding magic string
Status encode_magic_string(char *magic_string, EncodeInfo *encInfo)
{
    encode_data_to_image(magic_string, 2, encInfo->fptr_src_image, encInfo->fptr_stego_image, encInfo);
    return e_success;
}

// Function definition for Encode data to image
Status encode_data_to_image(char *data, int size, FILE *fptr_src_image, FILE *fptr_stego_image, EncodeInfo *encInfo)
{
    char buffer[8];
    for (int i = 0; i < size; i++)
    {
        fread(buffer, 8, 1, fptr_src_image);
        encode_byte_to_lsb(data[i], buffer);
        fwrite(buffer, 8, 1, fptr_stego_image);
    }
    return e_success;
}


// Function definition for encode byte to lsb
Status encode_byte_to_lsb(char data, char *image_buffer)
{
    unsigned int mask = 0x80; // 10000000 
    for (int i = 0; i < 8; i++)
    {
        // Clear LSB and OR with next bit of data
        image_buffer[i] = (image_buffer[i] & 0xFE) | ((data & mask) >> (7 - i));
        mask = mask >> 1;
    }                                                                                                                                                                                                                                                                                                                   
    return e_success; 
}


// Function definition for encode secret file extn size
Status encode_secret_file_extn_size(int size, FILE *fptr_src_image, FILE *fptr_stego_image)
{
    char str[32];

    // Read 32 bytes from the source image into buffer
    fread(str, 32, 1, fptr_src_image);

    // Encode the 32-bit integer (extension size) into the LSBs of the buffer
    encode_size_to_lsb(size, str);

    // Write the modified 32 bytes to the stego image
    fwrite(str, 32, 1, fptr_stego_image);

    return e_success;
}


// Function definition to encode size to lsb
Status encode_size_to_lsb(int size, char *image_buffer)
{
    unsigned int mask = 1 << 31;  // Mask to extract each bit from MSB to LSB (bit 31 to bit 0)

    for (int i = 0; i < 32; i++)
    {
        // Clear LSB of image byte and set it to the corresponding bit of size
        image_buffer[i] = (image_buffer[i] & 0xFE) | ((size & mask) >> (31 - i));           // Extract relevant bit from size and place into LSB

        // Shift mask to the right for the next bit
        mask = mask >> 1;
    }

    return e_success;
}


// Function definition to encode secret file extn
Status encode_secret_file_extn(char *file_extn, EncodeInfo *encInfo)
{
    // Encode each character of the extension into the image using LSB method
    encode_data_to_image(file_extn, strlen(file_extn), encInfo->fptr_src_image, encInfo->fptr_stego_image, encInfo);

    return e_success;
}


 
// Function definition for encode secret file size
Status encode_secret_file_size(int size, EncodeInfo *encInfo)
{
    char str[32];

    // Read 32 bytes from the source image file — each byte will be modified to store 1 bit
    fread(str, 32, 1, encInfo->fptr_src_image);

    // Encode the 32-bit size value into the LSBs of the 32 bytes
    encode_size_to_lsb(size, str);

    // Write the modified 32 bytes into the stego image file
    fwrite(str, 32, 1, encInfo->fptr_stego_image);

    return e_success;
}



// Function definition for encode secret file data
Status encode_secret_file_data(EncodeInfo *encInfo)
{
    // Move the file pointer to the beginning of the secret file
    fseek(encInfo->fptr_secret, 0, SEEK_SET);

    // Allocate a buffer to hold the entire secret file content
    char str[encInfo->size_secret_file];

    // Read the entire content of the secret file into the buffer
    fread(str, encInfo->size_secret_file, 1, encInfo->fptr_secret);

    // Encode the buffer data into the stego image using LSB technique
    encode_data_to_image(str, strlen(str), encInfo->fptr_src_image, encInfo->fptr_stego_image, encInfo);

    // Return success after encoding
    return e_success;
}



// Function definition for copying remaining data as it is
Status copy_remaining_img_data(FILE *fptr_src, FILE *fptr_dest)
{
    char ch;

    // Read each byte from source until EOF and write to destination
    while ((fread(&ch, 1, 1, fptr_src)) > 0)
    {
        fwrite(&ch, 1, 1, fptr_dest);
    }

    // Successfully copied all remaining image data
    return e_success;
}



// Function definition for do encoding called in main function
Status do_encoding(EncodeInfo *encInfo)
{
    // Step 1: Open files
    if (open_files(encInfo) == e_success)
    {
        printf("INFO : Open files is a success\n");
        printf("INFO : Done\n");
    }
    else
    {
        printf("Open files is a failure\n");
        return e_failure;
    }

    // Step 2: Check image capacity
    if (check_capacity(encInfo) == e_success)
    {
        printf("INFO : Check capacity is a success\n");
        printf("INFO : Done\n");
    }
    else
    {
        printf("Check capacity is a failure\n");
        return e_failure;
    }

    // Step 3: Copy BMP header
    if (copy_bmp_header(encInfo->fptr_src_image, encInfo->fptr_stego_image) == e_success)
    {
        printf("INFO : Copied bmp header successfully\n");
        printf("INFO : Done\n");
    }
    else
    {
        printf("Failed to copy bmp header\n");
        return e_failure;
    }

    // Step 4: Encode magic string
    if (encode_magic_string(MAGIC_STRING, encInfo) == e_success)
    {
        printf("INFO : Encoded magic string successfully\n");
        printf("INFO : Done\n");
    }
    else
    {
        printf("Failed to encode magic string\n");
        return e_failure;
    }

    // Step 5: Encode extension size of secret file
    strcpy(encInfo->extn_secret_file, strstr(encInfo->secret_fname, "."));
    if (encode_secret_file_extn_size(strlen(encInfo->extn_secret_file),encInfo->fptr_src_image,encInfo->fptr_stego_image) == e_success)
    {
        printf("INFO : Encoded secret file extn size successfully\n");
        printf("INFO : Done\n");
    }
    else
    {
        printf("Failed to encode secret file extn size\n");
        return e_failure;
    }

    // Step 6: Encode extension of secret file
    if (encode_secret_file_extn(encInfo->extn_secret_file, encInfo) == e_success)
    {
        printf("INFO : Encoded secret file extn successfully\n");
        printf("INFO : Done\n");
    }
    else
    {
        printf("Failed to encode secret file extn\n");
        return e_failure;
    }

    // Step 7: Encode size of secret file
    if (encode_secret_file_size(encInfo->size_secret_file, encInfo) == e_success)
    {
        printf("INFO : Encoded secret file size successfully\n");
        printf("INFO : Done\n");
    }
    else
    {
        printf("Failed to encode secret file size\n");
        return e_failure;
    }

    // Step 8: Encode data of secret file
    if (encode_secret_file_data(encInfo) == e_success)
    {
        printf("INFO : Encoded secret file data successfully\n");
        printf("INFO : Done\n");
    }
    else
    {
        printf("Failed to encode secret file data\n");
        return e_failure;
    }

    // Step 9: Copy remaining image data
    if (copy_remaining_img_data(encInfo->fptr_src_image, encInfo->fptr_stego_image) == e_success)
    {
        printf("INFO : Copied remaining data successfully\n");
        printf("INFO : Done\n");
    }
    else
    {
        printf("Failed to copy remaining data\n");
        return e_failure;
    }

    // All encoding steps succeeded
    return e_success;
}
