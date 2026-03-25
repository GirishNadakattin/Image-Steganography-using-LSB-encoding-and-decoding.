#include <stdio.h>
#include "encode.h"
#include "types.h"
#include "common.h"
#include <string.h>

/*
 * get_image_size_for_bmp():
 * Reads the width and height of a BMP file to calculate
 * the total image capacity (in bytes).
 * Formula: width * height * 3 (3 bytes per pixel)
 */
static uint get_image_size_for_bmp(FILE *fptr_image)
{
    uint width, height;

    // Move file pointer to byte 18 (where width info starts)
    fseek(fptr_image, 18, SEEK_SET);

    // Read width (4 bytes)
    fread(&width, sizeof(int), 1, fptr_image);

    // Read height (4 bytes)
    fread(&height, sizeof(int), 1, fptr_image);

    // Return total number of bytes used for pixel data
    return width * height * 3;
}

/*
 * open_files():
 * Opens the source BMP, secret, and output (stego) files.
 * Performs validation and prints appropriate messages.
 */
Status open_files(EncodeInfo *encInfo)
{
    printf("INFO : Opening required files\n");

    // Open source image file (read mode)
    encInfo->fptr_src_image = fopen(encInfo->src_image_fname, "r");
    if (encInfo->fptr_src_image == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->src_image_fname);
        return e_failure;
    }
    printf("INFO : Opened beautiful.bmp\n");

    // Open secret file (read mode)
    encInfo->fptr_secret = fopen(encInfo->secret_fname, "r");
    if (encInfo->fptr_secret == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->secret_fname);
        return e_failure;
    }
    printf("INFO : Opened secret.txt\n");

    // Open stego image (output) file (write mode)
    encInfo->fptr_stego_image = fopen(encInfo->stego_image_fname, "w");
    if (encInfo->fptr_stego_image == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->stego_image_fname);
        return e_failure;
    }
    printf("INFO : Opened output image\nINFO : Done\n");

    return e_success;
}

/*
 * read_and_validate_encode_args():
 * Validates the input arguments passed to encoding program.
 * Checks extensions and sets filenames in EncodeInfo struct.
 */
Status read_and_validate_encode_args(char *argv[], EncodeInfo *encInfo)
{
    // Check if source image has .bmp extension
    if (argv[2][0] != '.')
        if (strstr(argv[2], ".bmp"))
        {
            encInfo->src_image_fname = argv[2];
        }
        else
        {
            return e_failure;
        }
    else
    {
        return e_failure;
    }

    // Validate secret file extension (.txt, .c, .sh, .h)
    if (argv[3][0] != '.')
    {
        if (strstr(argv[3], ".txt") || strstr(argv[3], ".c") || strstr(argv[3], ".sh") || strstr(argv[3], ".h"))
        {
            encInfo->secret_fname = argv[3]; // Store secret file name
            strcpy(encInfo->extn_secret_file, strchr(argv[3], '.')); // Copy extension
        }
        else
            return e_failure;
    }
    else
    {
        return e_failure;
    }

    // Check for destination file (output BMP)
    if (argv[4] == NULL)
    {
        printf("INFO : Output File not mentioned. Creating stego.bmp as default\n");
        encInfo->stego_image_fname = "stego.bmp";
    }
    else if (argv[4][0]!= '.')
    {
        if (strstr(argv[4], ".bmp"))
        {
            encInfo->stego_image_fname = argv[4];
        }
        else
        {
            return e_failure;
        }
    }
    else
    {
        return e_failure;
    }

    return e_success;
}

/*
 * check_capacity():
 * Ensures that the BMP file can store all the secret data.
 */
Status check_capacity(EncodeInfo *encInfo)
{
    uint size = get_image_size_for_bmp(encInfo->fptr_src_image); // Total available image bytes
    printf("INFO : Checking for beautiful.bmp capacity to handle secret.txt\n");

    // Calculate required bytes for encoding
    uint reqd_size = (((strlen(MAGIC_STRING) + MAX_FILE_SUFFIX + sizeof(encInfo->extn_secret_file)
                        + sizeof(encInfo->size_secret_file) + get_file_size(encInfo->fptr_secret)) * 8) + 54);

    if (size > reqd_size)
    {
        printf("INFO : Done. Found OK\n");
        return e_success;
    }
    else
    {
        printf("Error : Image does not have enough capacity\n");
        printf("Required bytes : %u but Available bytes : %u\n", reqd_size, size);
        return e_failure;
    }
}

/*
 * encode_byte_to_lsb():
 * Encodes a single byte into 8 bytes of image data (LSB method).
 */
Status encode_byte_to_lsb(char data, char *image_buffer)
{
    if (image_buffer == NULL)
    {
        printf("Error : Image buffer is NULL\n");
        return e_failure;
    }

    char bit_data;
    for (int i = 7; i >= 0; i--)
    {
        bit_data = ((data >> i) & 1);               // Extract each bit
        image_buffer[7 - i] = image_buffer[7 - i] & (~1); // Clear LSB
        image_buffer[7 - i] = image_buffer[7 - i] | bit_data; // Set LSB with bit_data
    }
    return e_success;
}

/*----------------------------------------------------------
 * copy_bmp_header():
 * Copies the 54-byte BMP header from source to destination.
 *---------------------------------------------------------*/
Status copy_bmp_header(FILE *fptr_src_image, FILE *fptr_dest_image)
{
    unsigned char copyarr[54];
    rewind(fptr_src_image);
    fread(copyarr, 1, 54, fptr_src_image);
    printf("INFO : Copying image Header\n");
    fwrite(copyarr, 1, 54, fptr_dest_image);

    // Verify if all header bytes copied
    if (ftell(fptr_src_image) == ftell(fptr_dest_image))
    {
        printf("INFO : Done\n");
        return e_success;
    }
    else
    {
        printf("copying header failed\n");
        return e_failure;
    }
}

/*----------------------------------------------------------
 * encode_int_to_lsb():
 * Encodes an integer (32 bits) into 32 bytes of image data.
 *---------------------------------------------------------*/
Status encode_int_to_lsb(int size, char *image_buff)
{
    if (image_buff == NULL)
    {
        printf("Error : Image buffer is NULL\n");
        return e_failure;
    }

    char bit_data;
    for (int i = 31; i >= 0; i--)
    {
        bit_data = ((size >> i) & 1);
        image_buff[31 - i] = (image_buff[31 - i] & (~1));
        image_buff[31 - i] = (image_buff[31 - i] | bit_data);
    }
    return e_success;
}

/*----------------------------------------------------------
 * encode_magic_string():
 * Writes a known string ("MAGIC") to identify hidden data.
 *---------------------------------------------------------*/
Status encode_magic_string(const char *magic_string, EncodeInfo *encInfo)
{
    if (magic_string == NULL || encInfo == NULL)
    {
        printf("Error : NULL Parameters passed to encode_magic_string\n");
        return e_failure;
    }

    printf("INFO : Encoding Magic String Signature\n");
    char arr[8];
    for (int i = 0; i < strlen(magic_string); i++)
    {
        if (fread(arr, 1, 8, encInfo->fptr_src_image) != 8)
        {
            printf("Error : unable to read data from source image\n");
            return e_failure;
        }
        if (encode_byte_to_lsb(magic_string[i], arr) == e_success)
        {
            fwrite(arr, 1, 8, encInfo->fptr_stego_image);
        }
        else
        {
            printf("Error unable to encode data to destination file at %d character\n", i);
            return e_failure;
        }
    }
    printf("INFO : Done\n");
    return e_success;
}

/*
 * encode_secret_file_extn_size():
 * Stores the length of the secret file’s extension.
 */
Status encode_secret_file_extn_size(int size, EncodeInfo *encInfo)
{
    char arr[32];
    fread(arr, 32, 1, encInfo->fptr_src_image);

    if (encode_int_to_lsb(strlen(encInfo->extn_secret_file), arr) == e_success)
    {
        fwrite(arr, 32, 1, encInfo->fptr_stego_image);
        return e_success;
    }
    else
    {
        printf("Error : unable to encode secret file extension size!\n");
        return e_failure;
    }
}

/*
 * encode_secret_file_extn():
 * Hides the actual extension (e.g., ".txt") inside the image.
 */
Status encode_secret_file_extn(const char *file_extn, EncodeInfo *encInfo)
{
    char data[8];
    printf("INFO : Encoding secret.txt File Extension\n");

    for (int i = 0; i < strlen(file_extn); i++)
    {
        fread(data, 1, 8, encInfo->fptr_src_image);
        if (encode_byte_to_lsb(file_extn[i], data) == e_success)
        {
            fwrite(data, 1, 8, encInfo->fptr_stego_image);
        }
        else
        {
            printf("Error in encoding secret file extn\n");
            return e_failure;
        }
    }
    printf("INFO : Done\n");
    return e_success;
}

/*
 * get_file_size():
 * Returns total bytes of the given file.
 */
uint get_file_size(FILE *fptr)
{
    fseek(fptr, 0, SEEK_END);
    uint size = ftell(fptr);
    return size;
}

/*
 * encode_secret_file_size():
 * Encodes the size of the secret file (so it can be decoded later).
 */
Status encode_secret_file_size(long File_size, EncodeInfo *encInfo)
{
    char arr[32];
    printf("INFO : Encoding Secret.txt File Size\n");
    fread(arr, 1, 32, encInfo->fptr_src_image);

    if (encode_int_to_lsb(File_size, arr) == e_success)
    {
        fwrite(arr, 1, 32, encInfo->fptr_stego_image);
        printf("INFO : Done\n");
        return e_success;
    }
    else
    {
        printf("Error : Unable to encode secret file size\n");
        return e_failure;
    }
}

/*
 * encode_secret_file_data():
 * Encodes the actual secret file data byte by byte.
 */
Status encode_secret_file_data(EncodeInfo *encInfo)
{
    char arr[8];
    char ch;
    rewind(encInfo->fptr_secret);
    printf("INFO : Encoding secret.txt File Data\n");

    for (int i = 0; i < encInfo->size_secret_file; i++)
    {
        fread(&ch, 1, 1, encInfo->fptr_secret);
        fread(arr, 8, 1, encInfo->fptr_src_image);

        if (encode_byte_to_lsb(ch, arr) == e_success)
        {
            fwrite(arr, 8, 1, encInfo->fptr_stego_image);
        }
        else
        {
            printf("Error : Unable to encode secret data!\n");
            return e_failure;
        }
    }
    printf("INFO : Done\n");
    return e_success;
}
/*-
 * copy_remaining_img_data():
 * Copies leftover (unused) image data from source to output.
 */
Status copy_remaining_img_data(FILE *fptr_src, FILE *fptr_dest)
{
    char ch;
    printf("INFO : Copying Left Over Data\n");
    while (fread(&ch, 1, 1, fptr_src))
    {
        fwrite(&ch, 1, 1, fptr_dest);
    }
    printf("INFO : Done\n");
    return e_success;
}

/*
 * do_encoding():
 * The main function that coordinates the entire encoding process.*/
Status do_encoding(EncodeInfo *encInfo)
{
    if (open_files(encInfo) == e_success)
    {
        printf("INFO: ## Encoding Procedure Started ##\n");

        // Get the size of the secret file
        encInfo->size_secret_file = get_file_size(encInfo->fptr_secret);

        // Check image capacity
        if (check_capacity(encInfo) == e_success)
        {
            // Copy BMP header
            if (copy_bmp_header(encInfo->fptr_src_image, encInfo->fptr_stego_image) == e_success)
            {
                // Encode the magic string
                if (encode_magic_string(MAGIC_STRING, encInfo) == e_success)
                {
                    // Encode secret file extension size
                    if (encode_secret_file_extn_size(MAX_FILE_SUFFIX, encInfo) == e_success)
                    {
                        // Encode secret file extension
                        if (encode_secret_file_extn(encInfo->extn_secret_file, encInfo) == e_success)
                        {
                            // Encode secret file size
                            if (encode_secret_file_size(encInfo->size_secret_file, encInfo) == e_success)
                            {
                                // Encode secret file data
                                if (encode_secret_file_data(encInfo) == e_success)
                                {
                                    // Copy leftover image data
                                    if (copy_remaining_img_data(encInfo->fptr_src_image, encInfo->fptr_stego_image) == e_success)
                                    {
                                        printf("INFO : ## Encoding Done Successfully ##\n");

                                        // Close all files
                                        fclose(encInfo->fptr_src_image);
                                        fclose(encInfo->fptr_secret);
                                        fclose(encInfo->fptr_stego_image);
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
        else
        {
            printf("Capacity check Failed\n");
        }
    }
    else
    {
        printf("Opening Files Failed\n");
    }
}
