/* CAST-128 CLI Utility
 * 
 * A command-line tool for encrypting and decrypting files using CAST-128 cipher
 * Supports CBC and ECB modes
 * 
 * Usage:
 *   cast128 -e|-d -k <key> -i <input> -o <output> [-m cbc|ecb] [-v <iv>]
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "Cast128.h"

#define BUFFER_SIZE 8192
#define IV_SIZE 8

/* Mode of operation */
typedef enum {
    MODE_ECB,
    MODE_CBC
} CipherMode;

/* Operation type */
typedef enum {
    OP_ENCRYPT,
    OP_DECRYPT
} Operation;

/* Configuration structure */
typedef struct {
    Operation operation;
    CipherMode mode;
    char* keyHex;
    char* inputFile;
    char* outputFile;
    char* ivHex;
    int verbose;
} Config;

/* Convert hex string to bytes */
int hexToBytes(const char* hex, BYTE* bytes, int maxLen) {
    int len = strlen(hex);
    if (len % 2 != 0) {
        fprintf(stderr, "Error: Hex string must have even length\n");
        return -1;
    }
    
    int byteLen = len / 2;
    if (byteLen > maxLen) {
        fprintf(stderr, "Error: Hex string too long (max %d bytes)\n", maxLen);
        return -1;
    }
    
    for (int i = 0; i < byteLen; i++) {
        char buf[3] = {hex[i*2], hex[i*2+1], 0};
        bytes[i] = (BYTE)strtol(buf, NULL, 16);
    }
    
    return byteLen;
}

/* Convert bytes to hex string */
void bytesToHex(const BYTE* bytes, int len, char* hex) {
    for (int i = 0; i < len; i++) {
        sprintf(hex + i*2, "%02x", bytes[i]);
    }
    hex[len*2] = 0;
}

/* Generate random IV */
void generateIV(BYTE* iv) {
    srand((unsigned int)time(NULL));
    for (int i = 0; i < IV_SIZE; i++) {
        iv[i] = (BYTE)(rand() % 256);
    }
}

/* XOR two blocks */
void xorBlocks(BYTE* dest, const BYTE* src1, const BYTE* src2, int len) {
    for (int i = 0; i < len; i++) {
        dest[i] = src1[i] ^ src2[i];
    }
}

/* PKCS#7 padding */
int addPadding(BYTE* block, int dataLen) {
    int padLen = CAST_BLOCKSIZE - dataLen;
    for (int i = dataLen; i < CAST_BLOCKSIZE; i++) {
        block[i] = (BYTE)padLen;
    }
    return CAST_BLOCKSIZE;
}

/* Remove PKCS#7 padding */
int removePadding(BYTE* block) {
    BYTE padLen = block[CAST_BLOCKSIZE - 1];
    
    if (padLen == 0 || padLen > CAST_BLOCKSIZE) {
        return -1;
    }
    
    // Verify padding
    for (int i = CAST_BLOCKSIZE - padLen; i < CAST_BLOCKSIZE; i++) {
        if (block[i] != padLen) {
            return -1;
        }
    }
    
    return CAST_BLOCKSIZE - padLen;
}

/* Encrypt file in ECB mode */
int encryptFileECB(const char* input, const char* output, LONG* key, int verbose) {
    FILE* fin = fopen(input, "rb");
    if (!fin) {
        fprintf(stderr, "Error: Cannot open input file '%s'\n", input);
        return -1;
    }
    
    FILE* fout = fopen(output, "wb");
    if (!fout) {
        fprintf(stderr, "Error: Cannot create output file '%s'\n", output);
        fclose(fin);
        return -1;
    }
    
    BYTE block[CAST_BLOCKSIZE];
    int bytesRead;
    long totalBytes = 0;
    
    while ((bytesRead = fread(block, 1, CAST_BLOCKSIZE, fin)) > 0) {
        if (bytesRead < CAST_BLOCKSIZE) {
            addPadding(block, bytesRead);
        }
        
        castEncrypt(key, block);
        fwrite(block, 1, CAST_BLOCKSIZE, fout);
        totalBytes += CAST_BLOCKSIZE;
    }
    
    fclose(fin);
    fclose(fout);
    
    if (verbose) {
        printf("Encrypted %ld bytes (ECB mode)\n", totalBytes);
    }
    
    return 0;
}

/* Decrypt file in ECB mode */
int decryptFileECB(const char* input, const char* output, LONG* key, int verbose) {
    FILE* fin = fopen(input, "rb");
    if (!fin) {
        fprintf(stderr, "Error: Cannot open input file '%s'\n", input);
        return -1;
    }
    
    FILE* fout = fopen(output, "wb");
    if (!fout) {
        fprintf(stderr, "Error: Cannot create output file '%s'\n", output);
        fclose(fin);
        return -1;
    }
    
    BYTE block[CAST_BLOCKSIZE];
    int bytesRead;
    long totalBytes = 0;
    int isLastBlock = 0;
    
    while ((bytesRead = fread(block, 1, CAST_BLOCKSIZE, fin)) > 0) {
        if (bytesRead < CAST_BLOCKSIZE) {
            fprintf(stderr, "Error: Invalid encrypted file (size not multiple of block size)\n");
            fclose(fin);
            fclose(fout);
            return -1;
        }
        
        // Check if this is the last block
        long pos = ftell(fin);
        isLastBlock = (fgetc(fin) == EOF);
        fseek(fin, pos, SEEK_SET);
        
        castDecrypt(key, block);
        
        if (isLastBlock) {
            // Remove padding from last block
            int dataLen = removePadding(block);
            if (dataLen < 0) {
                fprintf(stderr, "Error: Invalid padding\n");
                fclose(fin);
                fclose(fout);
                return -1;
            }
            fwrite(block, 1, dataLen, fout);
            totalBytes += dataLen;
        } else {
            fwrite(block, 1, CAST_BLOCKSIZE, fout);
            totalBytes += CAST_BLOCKSIZE;
        }
    }
    
    fclose(fin);
    fclose(fout);
    
    if (verbose) {
        printf("Decrypted %ld bytes (ECB mode)\n", totalBytes);
    }
    
    return 0;
}

/* Encrypt file in CBC mode */
int encryptFileCBC(const char* input, const char* output, LONG* key, BYTE* iv, int verbose) {
    FILE* fin = fopen(input, "rb");
    if (!fin) {
        fprintf(stderr, "Error: Cannot open input file '%s'\n", input);
        return -1;
    }
    
    FILE* fout = fopen(output, "wb");
    if (!fout) {
        fprintf(stderr, "Error: Cannot create output file '%s'\n", output);
        fclose(fin);
        return -1;
    }
    
    // Write IV to output file
    fwrite(iv, 1, IV_SIZE, fout);
    
    BYTE block[CAST_BLOCKSIZE];
    BYTE prevBlock[CAST_BLOCKSIZE];
    memcpy(prevBlock, iv, IV_SIZE);
    
    int bytesRead;
    long totalBytes = 0;
    
    while ((bytesRead = fread(block, 1, CAST_BLOCKSIZE, fin)) > 0) {
        if (bytesRead < CAST_BLOCKSIZE) {
            addPadding(block, bytesRead);
        }
        
        xorBlocks(block, block, prevBlock, CAST_BLOCKSIZE);
        castEncrypt(key, block);
        memcpy(prevBlock, block, CAST_BLOCKSIZE);
        
        fwrite(block, 1, CAST_BLOCKSIZE, fout);
        totalBytes += CAST_BLOCKSIZE;
    }
    
    fclose(fin);
    fclose(fout);
    
    if (verbose) {
        printf("Encrypted %ld bytes (CBC mode)\n", totalBytes + IV_SIZE);
        char ivHex[IV_SIZE*2+1];
        bytesToHex(iv, IV_SIZE, ivHex);
        printf("IV: %s\n", ivHex);
    }
    
    return 0;
}

/* Decrypt file in CBC mode */
int decryptFileCBC(const char* input, const char* output, LONG* key, int verbose) {
    FILE* fin = fopen(input, "rb");
    if (!fin) {
        fprintf(stderr, "Error: Cannot open input file '%s'\n", input);
        return -1;
    }
    
    FILE* fout = fopen(output, "wb");
    if (!fout) {
        fprintf(stderr, "Error: Cannot create output file '%s'\n", output);
        fclose(fin);
        return -1;
    }
    
    // Read IV from input file
    BYTE iv[IV_SIZE];
    if (fread(iv, 1, IV_SIZE, fin) != IV_SIZE) {
        fprintf(stderr, "Error: Cannot read IV from encrypted file\n");
        fclose(fin);
        fclose(fout);
        return -1;
    }
    
    if (verbose) {
        char ivHex[IV_SIZE*2+1];
        bytesToHex(iv, IV_SIZE, ivHex);
        printf("IV: %s\n", ivHex);
    }
    
    BYTE block[CAST_BLOCKSIZE];
    BYTE prevBlock[CAST_BLOCKSIZE];
    BYTE tempBlock[CAST_BLOCKSIZE];
    memcpy(prevBlock, iv, IV_SIZE);
    
    int bytesRead;
    long totalBytes = 0;
    int isLastBlock = 0;
    
    while ((bytesRead = fread(block, 1, CAST_BLOCKSIZE, fin)) > 0) {
        if (bytesRead < CAST_BLOCKSIZE) {
            fprintf(stderr, "Error: Invalid encrypted file (size not multiple of block size)\n");
            fclose(fin);
            fclose(fout);
            return -1;
        }
        
        // Check if this is the last block
        long pos = ftell(fin);
        isLastBlock = (fgetc(fin) == EOF);
        fseek(fin, pos, SEEK_SET);
        
        memcpy(tempBlock, block, CAST_BLOCKSIZE);
        castDecrypt(key, block);
        xorBlocks(block, block, prevBlock, CAST_BLOCKSIZE);
        memcpy(prevBlock, tempBlock, CAST_BLOCKSIZE);
        
        if (isLastBlock) {
            // Remove padding from last block
            int dataLen = removePadding(block);
            if (dataLen < 0) {
                fprintf(stderr, "Error: Invalid padding\n");
                fclose(fin);
                fclose(fout);
                return -1;
            }
            fwrite(block, 1, dataLen, fout);
            totalBytes += dataLen;
        } else {
            fwrite(block, 1, CAST_BLOCKSIZE, fout);
            totalBytes += CAST_BLOCKSIZE;
        }
    }
    
    fclose(fin);
    fclose(fout);
    
    if (verbose) {
        printf("Decrypted %ld bytes (CBC mode)\n", totalBytes);
    }
    
    return 0;
}

/* Print usage information */
void printUsage(const char* progName) {
    printf("CAST-128 File Encryption/Decryption Utility\n");
    printf("Based on CAST-128 cipher by Carlisle Adams\n");
    printf("\n");
    printf("Usage: %s [OPTIONS]\n", progName);
    printf("\n");
    printf("Required options:\n");
    printf("  -e              Encrypt mode\n");
    printf("  -d              Decrypt mode\n");
    printf("  -k <hex>        Encryption key (32 hex digits = 128 bits)\n");
    printf("                  Example: 0123456789ABCDEF0123456789ABCDEF\n");
    printf("  -i <file>       Input file\n");
    printf("  -o <file>       Output file\n");
    printf("\n");
    printf("Optional:\n");
    printf("  -m <mode>       Mode of operation: ecb or cbc (default: cbc)\n");
    printf("  -v <hex>        IV for CBC mode (16 hex digits = 64 bits)\n");
    printf("                  If not specified, random IV will be generated\n");
    printf("  -q              Quiet mode (no verbose output)\n");
    printf("  -h              Show this help message\n");
    printf("\n");
    printf("Examples:\n");
    printf("  Encrypt file with CBC mode (default):\n");
    printf("    %s -e -k 0123456789ABCDEF0123456789ABCDEF -i plain.txt -o cipher.bin\n", progName);
    printf("\n");
    printf("  Decrypt file:\n");
    printf("    %s -d -k 0123456789ABCDEF0123456789ABCDEF -i cipher.bin -o plain.txt\n", progName);
    printf("\n");
    printf("  Encrypt with ECB mode:\n");
    printf("    %s -e -k 0123456789ABCDEF0123456789ABCDEF -i plain.txt -o cipher.bin -m ecb\n", progName);
    printf("\n");
}

/* Parse command line arguments */
int parseArgs(int argc, char* argv[], Config* config) {
    // Initialize config
    memset(config, 0, sizeof(Config));
    config->mode = MODE_CBC;
    config->verbose = 1;
    
    if (argc < 2) {
        return -1;
    }
    
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
            return -1;
        } else if (strcmp(argv[i], "-e") == 0) {
            config->operation = OP_ENCRYPT;
        } else if (strcmp(argv[i], "-d") == 0) {
            config->operation = OP_DECRYPT;
        } else if (strcmp(argv[i], "-k") == 0 && i+1 < argc) {
            config->keyHex = argv[++i];
        } else if (strcmp(argv[i], "-i") == 0 && i+1 < argc) {
            config->inputFile = argv[++i];
        } else if (strcmp(argv[i], "-o") == 0 && i+1 < argc) {
            config->outputFile = argv[++i];
        } else if (strcmp(argv[i], "-m") == 0 && i+1 < argc) {
            i++;
            if (strcmp(argv[i], "ecb") == 0) {
                config->mode = MODE_ECB;
            } else if (strcmp(argv[i], "cbc") == 0) {
                config->mode = MODE_CBC;
            } else {
                fprintf(stderr, "Error: Invalid mode '%s'\n", argv[i]);
                return -1;
            }
        } else if (strcmp(argv[i], "-v") == 0 && i+1 < argc) {
            config->ivHex = argv[++i];
        } else if (strcmp(argv[i], "-q") == 0) {
            config->verbose = 0;
        } else {
            fprintf(stderr, "Error: Unknown option '%s'\n", argv[i]);
            return -1;
        }
    }
    
    // Validate required parameters
    if (!config->keyHex) {
        fprintf(stderr, "Error: Key is required (-k option)\n");
        return -1;
    }
    if (!config->inputFile) {
        fprintf(stderr, "Error: Input file is required (-i option)\n");
        return -1;
    }
    if (!config->outputFile) {
        fprintf(stderr, "Error: Output file is required (-o option)\n");
        return -1;
    }
    
    return 0;
}

int main(int argc, char* argv[]) {
    Config config;
    BYTE userKey[CAST_USERKEY_SIZE];
    BYTE iv[IV_SIZE];
    LONG key[CAST_KEYSIZE];
    
    // Parse arguments
    if (parseArgs(argc, argv, &config) != 0) {
        printUsage(argv[0]);
        return 1;
    }
    
    // Convert hex key to bytes
    if (hexToBytes(config.keyHex, userKey, CAST_USERKEY_SIZE) != CAST_USERKEY_SIZE) {
        fprintf(stderr, "Error: Key must be exactly 32 hex digits (128 bits)\n");
        return 1;
    }
    
    // Initialize CAST-128 key schedule
    castKeyInit(key, userKey);
    
    if (config.verbose) {
        printf("CAST-128 Cipher - %s mode\n", 
               config.operation == OP_ENCRYPT ? "Encryption" : "Decryption");
        printf("Mode: %s\n", config.mode == MODE_CBC ? "CBC" : "ECB");
        printf("Input:  %s\n", config.inputFile);
        printf("Output: %s\n", config.outputFile);
    }
    
    int result = 0;
    
    if (config.operation == OP_ENCRYPT) {
        if (config.mode == MODE_CBC) {
            if (config.ivHex) {
                if (hexToBytes(config.ivHex, iv, IV_SIZE) != IV_SIZE) {
                    fprintf(stderr, "Error: IV must be exactly 16 hex digits (64 bits)\n");
                    return 1;
                }
            } else {
                generateIV(iv);
            }
            result = encryptFileCBC(config.inputFile, config.outputFile, key, iv, config.verbose);
        } else {
            result = encryptFileECB(config.inputFile, config.outputFile, key, config.verbose);
        }
    } else {
        if (config.mode == MODE_CBC) {
            result = decryptFileCBC(config.inputFile, config.outputFile, key, config.verbose);
        } else {
            result = decryptFileECB(config.inputFile, config.outputFile, key, config.verbose);
        }
    }
    
    if (result == 0 && config.verbose) {
        printf("Operation completed successfully!\n");
    }
    
    return result;
}

