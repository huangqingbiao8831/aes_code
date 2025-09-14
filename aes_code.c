#include <openssl/aes.h> // AES 相关的头文件
#include <openssl/evp.h> // EVP 接口，更推荐使用，因为它更通用和安全
#include <openssl/rand.h> // 用于生成随机 IV
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

// 辅助函数：将字节数组转换为十六进制字符串
void bytes_to_hex(const unsigned char* data, size_t len, char* hex_str) {
    for (size_t i = 0; i < len; i++) {
        sprintf(&hex_str[i * 2], "%02x", data[i]);
    }
    hex_str[len * 2] = '\0';
}
#define AES_KEY_LENGTH 32
#define AES_BLOCK_SIZE 16

static const char encoding_table[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
/**
 * @brief 计算给定输入长度的字符串进行 Base64 编码后所需的输出缓冲区大小。
 * 结果不包含 null 终止符。
 * @param input_len 原始字符串的长度。
 * @return 编码后所需的最小缓冲区大小。
 */
size_t base64_encoded_size(size_t input_len) {
    // 每 3 个字节编码成 4 个 Base64 字符
    // (input_len + 2) / 3 计算需要多少个 3字节块 (向上取整)
    // 然后乘以 4 得到 Base64 字符数
    return ((input_len + 2) / 3) * 4;
}

/**
 * @brief 将给定的字符串（或二进制数据）进行 Base64 编码。
 * @param input 要编码的原始数据指针。
 * @param input_len 原始数据的长度。
 * @param output 存储编码结果的缓冲区指针。
 * @param output_len 编码结果缓冲区的最大容量（包括 null 终止符的空间）。
 * @return 实际写入 output 的字节数（不包括 null 终止符），
 * 如果 output 缓冲区太小，则返回 (size_t)-1。
 */
size_t base64_encode(const unsigned char *input, size_t input_len, char *output, size_t output_len) {
    size_t i, j;
    size_t required_len = base64_encoded_size(input_len);

    // 检查输出缓冲区是否足够大 (至少需要 required_len + 1 for '\0')
    if (output == NULL || output_len <= required_len) {
        return (size_t)-1; // 缓冲区太小，返回错误
    }

    for (i = 0, j = 0; i < input_len; i += 3, j += 4) {
        // 将 3 个字节的数据组合成一个 24 位无符号整数
        // 例如：input[i] (8位) input[i+1] (8位) input[i+2] (8位)
        unsigned int val = (unsigned int)input[i] << 16;
        if (i + 1 < input_len) {
            val |= (unsigned int)input[i+1] << 8;
        }
        if (i + 2 < input_len) {
            val |= (unsigned int)input[i+2];
        }

        // 从 24 位整数中提取 4 个 6 位的值，并映射到 Base64 编码表
        output[j+0] = encoding_table[(val >> 18) & 0x3F]; // 第1个6位
        output[j+1] = encoding_table[(val >> 12) & 0x3F]; // 第2个6位
        output[j+2] = encoding_table[(val >> 6) & 0x3F];  // 第3个6位
        output[j+3] = encoding_table[val & 0x3F];         // 第4个6位
    }

    // 处理末尾的填充字符 '='
    switch (input_len % 3) {
        case 1: // 剩一个字节，补两个 '='
            output[j-1] = '=';
            output[j-2] = '=';
            break;
        case 2: // 剩两个字节，补一个 '='
            output[j-1] = '=';
            break;
        case 0: // 刚好整除，无需填充
            break;
    }

    // 添加字符串终止符
    output[required_len] = '\0';
    return required_len;
}

//把base64编码使用urlencode
int should_encode(char c) {
    // 保留字符：字母、数字和一些特殊符号
    if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') {
        return 0; // 不需要编码
    }
    return 1; // 需要编码
}

// URL 编码函数
char *urlencode(const char *str) {
    if (str == NULL) {
        return NULL;
    }

    // 动态分配内存
    // 最坏情况：每个字符都编码成 "%xx" (3个字节)
    char *encoded_str = (char *)malloc(strlen(str) * 3 + 1);
    
    if (encoded_str == NULL) {
        return NULL;
    }

    char *p_dest = encoded_str;
    const char *p_src = str;

    while (*p_src != '\0') {
        // 如果是空格，编码为 '+'
        if (*p_src == ' ') {
            *p_dest++ = '+';
        }
        // 如果是需要编码的字符
        else if (should_encode(*p_src)) {
            // 格式化为 %xx
            sprintf(p_dest, "%%%02X", (unsigned char)*p_src);
            p_dest += 3;
        }
        // 不需要编码的字符，直接复制
        else {
            *p_dest++ = *p_src;
        }
        p_src++;
    }

    // 在字符串末尾添加空终止符
    *p_dest = '\0';
    return encoded_str;
}


int main(int argc ,char **argv) {
    // -----------------------------------------------------------
    // 1. 定义密钥和初始化向量 (IV)
    // -----------------------------------------------------------
    // AES-128 密钥长度为 16 字节 (128 位)
    unsigned char key[AES_KEY_LENGTH]={'1','2','3','4','5','6','7','8', \
                                        '1','2','3','4','5','6','7','8',}; // AES_KEY_LENGTH 是 32
    // 初始化向量 (IV) 长度为 16 字节
    unsigned char iv[AES_BLOCK_SIZE]={'a','2','3','4','5','6','7','8',
                                      'b','2','3','4','5','6','7','8'};  // AES_BLOCK_SIZE 是 16

    // 实际应用中，密钥和 IV 应该安全生成或传输。
    // 这里为了示例方便，使用固定值，但在生产环境中切勿硬编码！
    // 密钥：通常从安全来源获取，或通过 KDF (Key Derivation Function) 生成
    //memset(key, 'K', AES_KEY_LENGTH); // 示例密钥，用字符 'K' 填充
    // IV：对于 CBC 模式，IV 必须是随机的，并且每次加密都不同，但需要和密文一起传输给解密方。
    // 建议使用 RAND_bytes() 来生成随机 IV
    //if (!RAND_bytes(iv, AES_BLOCK_SIZE)) {
    //    fprintf(stderr, "Error generating random IV\n");
    //    return 1;
    //}
    if (argc < 2)
    {
       printf("commd: ./aes_code 18913011709 \n");
       return 0;
    }
   

    printf("iv:%s,\n",iv);

    // -----------------------------------------------------------
    // 2. 准备明文
    // -----------------------------------------------------------
    //const char* plaintext = "18913011709";
    //const char* plaintext = "18086118288";
    //const char* plaintext = "13391387808";
    //const char* plaintext = "13699097436";
    const char *plaintext = argv[1]; //号码从参数中输入...
    int plaintext_len = strlen(plaintext);

    // 计算密文和解密后明文的最大可能缓冲区大小
    // EVP_CIPHER_CTX_block_size - 1 用于确保有足够的空间容纳填充
    int ciphertext_max_len = plaintext_len + AES_BLOCK_SIZE; // 密文长度可能因填充而增加
    int decryptedtext_max_len = plaintext_len + AES_BLOCK_SIZE;

    unsigned char* ciphertext = (unsigned char*)malloc(ciphertext_max_len);
    unsigned char* decryptedtext = (unsigned char*)malloc(decryptedtext_max_len);

    if (!ciphertext || !decryptedtext) {
        fprintf(stderr, "Memory allocation failed\n");
        return 1;
    }
    memset(ciphertext, 0, ciphertext_max_len);
    memset(decryptedtext, 0, decryptedtext_max_len);

    // -----------------------------------------------------------
    // 3. 加密过程 (推荐使用 EVP 接口)
    // -----------------------------------------------------------
    EVP_CIPHER_CTX* encrypt_ctx = EVP_CIPHER_CTX_new();
    int len;
    int ciphertext_len = 0;

    if (!encrypt_ctx) {
        fprintf(stderr, "Error creating encrypt context\n");
        goto cleanup;
    }

    // 初始化加密上下文：使用 AES-128-CBC 模式，key 和 IV
    // EVP_aes_128_cbc() 是 AES-128 位 CBC 模式的 EVP_CIPHER 对象
    if (1 != EVP_EncryptInit_ex(encrypt_ctx, EVP_aes_128_cbc(), NULL, key, iv)) {
        fprintf(stderr, "EVP_EncryptInit_ex failed\n");
        goto cleanup;
    }

    // 提供明文数据给加密器
    if (1 != EVP_EncryptUpdate(encrypt_ctx, ciphertext, &len, (const unsigned char*)plaintext, plaintext_len)) {
        fprintf(stderr, "EVP_EncryptUpdate failed\n");
        goto cleanup;
    }
    ciphertext_len += len;

    // 完成加密，处理任何剩余数据和填充
    if (1 != EVP_EncryptFinal_ex(encrypt_ctx, ciphertext + len, &len)) {
        fprintf(stderr, "EVP_EncryptFinal_ex failed\n");
        goto cleanup;
    }
    ciphertext_len += len;

    // -----------------------------------------------------------
    // 4. 打印加密结果
    // -----------------------------------------------------------
    char* hex_iv = (char*)malloc(AES_BLOCK_SIZE * 2 + 1);
    char* hex_ciphertext = (char*)malloc(ciphertext_len * 2 + 1);
    int iv_ciphertxt_base64_input = 0;

    //base64...
    char* base64_iv_ciphertext = (char*)malloc(512);// add for test
    char* iv_ciphertext = (char*)malloc(128);

    if (!hex_iv || !hex_ciphertext||!base64_iv_ciphertext||!iv_ciphertext) {
        fprintf(stderr, "Memory allocation for hex strings failed\n");
        goto cleanup;
    }

    bytes_to_hex(iv, AES_BLOCK_SIZE, hex_iv);
    bytes_to_hex(ciphertext, ciphertext_len, hex_ciphertext);
    memcpy(iv_ciphertext,iv,16);
    memcpy(iv_ciphertext+16,ciphertext,ciphertext_len);
    iv_ciphertxt_base64_input = 16 + ciphertext_len;
    //转化成base64...
    //size_t base64_encode(const unsigned char *input, size_t input_len, char *output, size_t output_len)
    base64_encode(iv_ciphertext,iv_ciphertxt_base64_input,base64_iv_ciphertext,512);
    //转化成urlencode字符串
    char *urlEncodeStr = urlencode(base64_iv_ciphertext);

    printf("urlencode:%s \n",urlEncodeStr);
    printf("iv+iv_ciphertext base64 out:%s\n",base64_iv_ciphertext);


    printf("Original Plaintext: %s\n", plaintext);
    printf("IV (hex):           %s\n", hex_iv);
    printf("Ciphertext (hex):   %s\n", hex_ciphertext);
    printf("Ciphertext Length:  %d bytes\n", ciphertext_len);
    //---转成base64----
    // base64_encode(plaintext, strlen(plaintext), hex_ciphertext, ciphertext_len);
    // printf("base64 out:\n",hex_ciphertext);

    // -----------------------------------------------------------
    // 5. 解密过程 (推荐使用 EVP 接口)
    // -----------------------------------------------------------
    EVP_CIPHER_CTX* decrypt_ctx = EVP_CIPHER_CTX_new();
    int decryptedtext_len = 0;

    if (!decrypt_ctx) {
        fprintf(stderr, "Error creating decrypt context\n");
        goto cleanup;
    }

    // 初始化解密上下文：使用 AES-128-CBC 模式，key 和 IV
    if (1 != EVP_DecryptInit_ex(decrypt_ctx, EVP_aes_128_cbc(), NULL, key, iv)) {
        fprintf(stderr, "EVP_DecryptInit_ex failed\n");
        goto cleanup;
    }

    // 提供密文数据给解密器
    if (1 != EVP_DecryptUpdate(decrypt_ctx, decryptedtext, &len, ciphertext, ciphertext_len)) {
        fprintf(stderr, "EVP_DecryptUpdate failed\n");
        goto cleanup;
    }
    decryptedtext_len += len;

    // 完成解密，处理任何剩余数据和填充
    if (1 != EVP_DecryptFinal_ex(decrypt_ctx, decryptedtext + len, &len)) {
        fprintf(stderr, "EVP_DecryptFinal_ex failed\n");
        goto cleanup;
    }
    decryptedtext_len += len;

    // 在打印前确保字符串以 null 结尾
    decryptedtext[decryptedtext_len] = '\0';

    // -----------------------------------------------------------
    // 6. 打印解密结果
    // -----------------------------------------------------------
    printf("Decrypted Plaintext: %s\n", decryptedtext);
    printf("Decrypted IVtext: %s\n", decryptedtext);

    // -----------------------------------------------------------
    // 清理资源
    // -----------------------------------------------------------
cleanup:
    EVP_CIPHER_CTX_free(encrypt_ctx);
    EVP_CIPHER_CTX_free(decrypt_ctx);
    free(ciphertext);
    free(decryptedtext);
    free(hex_iv);
    free(hex_ciphertext);
    free(urlEncodeStr);

    return 0;
}
