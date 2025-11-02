/*   CHITAMBAR.G.M
     25008_020
     -------------------STEGANOGRAPHY PROJECT --------------------
     Description -This project implements a steganography system using the Least Significant Bit (LSB) technique 
     to hide secret data inside a BMP image. It enables users to encode a secret text file into an image 
     and later decode it back without altering the visible appearance of the image.
*/


#include <stdio.h>
#include <string.h>
#include "encode.h"
#include "decode.h"
#include "types.h"

int main(int argc, char* argv[])
{
    printf("==============================================================\n");
    printf("                    STEGANOGRAPHY PROJECT           \n");
    printf("==============================================================\n\n");
    // Step 1: Validate number of command-line arguments
    if (argc < 3)
    {
        printf("For Encoding ./a.out -e beautiful.bmp secret.txt [stego.bmp]\n");
        printf("For Decoding ./a.out -d stego.bmp [data.txt]\n");
        return 1;  // Exit if insufficient arguments
    }

    EncodeInfo E1;  // Struct to hold encoding-related info

    // Step 2: Determine the operation type: encode or decode
    int result = check_operation_type(argv);

    // Step 3: If encoding operation
    if (result == e_encode)
    {
        // Ensure required encoding arguments are provided
        if (argc < 4)
        {
            printf("[Error] Not enough arguments\n");
            return e_failure;
        }

        printf("##  Encoding Started  ##\n");

        // Step 4: Validate and load encoding arguments
        if (read_and_validate_encode_args(argv, &E1) == e_success)
        {
            printf("[INFO] Validating command-line arguments...\n");

            // Step 5: Perform encoding
            if (do_encoding(&E1) == e_success)
            {
                printf("[INFO] Encoded stego image saved as: %s\n", E1.stego_image_fname);
                printf("------------Encoded successfully!---------------\n");
            }
            else
            {
                printf("[ERROR] Failed to Encode\n");
                return 1;
            }
        }
        else
        {
            printf("[ERROR] failed to read/validate encode args\n");
            return 1;
        }
    }
    // Step 6: If decoding operation
    else if (result == e_decode)
    {
        // Validate minimum arguments for decoding
        if (argc < 3)
        {
            printf("[ERROR] Not enough arguments for decoding\n");
            return e_failure;
        }

        DecodeInfo D1;  // Struct to hold decoding-related info
        printf("## Decoding Started ##\n");

        // Step 7: Validate and load decoding arguments
        if (read_and_validate_decode_args(argv, &D1) == e_success)
        {
            printf("[INFO] Validating decode arguments...\n");

            // Step 8: Perform decoding
            if (do_decoding(&D1) == e_success)
            {
                printf("[INFO] Decoded secret file saved as: %s\n", D1.d_secret_fname);
                printf("------------Decoded successfully!---------------\n");
            }
            else
            {
                printf("[ERROR] Failed to decode\n");
                return 1;
            }
        }
        else
        {
            printf("[ERROR] Failed to read/validate decode args\n");
            return 1;
        }
    }
    // Step 9: Unsupported operation
    else if (result == e_unsupported)
    {
        printf("[Error] Invalid option\n");
        printf("For Encoding ./a.out -e beautiful.bmp secret.txt [stego.bmp]\n");
        printf("For Decoding ./a.out -d stego.bmp [data.txt]\n");
        return 1;
    }

    return 0; // Program completed
}

// Function to check whether the user chose -e or -d
OperationType check_operation_type(char *argv[])
{
    if (strcmp(argv[1], "-e") == 0)
    {
        return e_encode;  // Encoding mode
    }
    else if (strcmp(argv[1], "-d") == 0)
    {
        return e_decode;  // Decoding mode
    }
    else
    {
        return e_unsupported;  // Invalid option
    }
}
