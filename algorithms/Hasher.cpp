#include "algorithms/Hasher.h"

unsigned int Hasher::rotateLeft(unsigned int value, int bits)
{
    return (value << bits) | (value >> (32 - bits));
}

std::string Hasher::sha1(const std::string &input)
{
    unsigned int h[5] = {0x67452301u, 0xEFCDAB89u, 0x98BADCFEu, 0x10325476u, 0xC3D2E1F0u};

    std::string data = input;
    unsigned long long bitLength = static_cast<unsigned long long>(input.size()) * 8;
    data += static_cast<char>(0x80);
    while (data.size() % 64 != 56)
        data += static_cast<char>(0);
    for (int i = 7; i >= 0; i--)
        data += static_cast<char>((bitLength >> (i * 8)) & 0xFF);

    for (std::size_t start = 0; start < data.size(); start += 64)
    {
        unsigned int w[80];
        for (int i = 0; i < 16; i++)
        {
            w[i] = 0;
            for (int j = 0; j < 4; j++)
                w[i] = (w[i] << 8) | static_cast<unsigned char>(data[start + i * 4 + j]);
        }
        for (int i = 16; i < 80; i++)
            w[i] = rotateLeft(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);

        unsigned int a = h[0], b = h[1], c = h[2], d = h[3], e = h[4];
        for (int i = 0; i < 80; i++)
        {
            unsigned int f, k;
            if (i < 20)
            {
                f = (b & c) | (~b & d);
                k = 0x5A827999u;
            }
            else if (i < 40)
            {
                f = b ^ c ^ d;
                k = 0x6ED9EBA1u;
            }
            else if (i < 60)
            {
                f = (b & c) | (b & d) | (c & d);
                k = 0x8F1BBCDCu;
            }
            else
            {
                f = b ^ c ^ d;
                k = 0xCA62C1D6u;
            }
            unsigned int temp = rotateLeft(a, 5) + f + e + k + w[i];
            e = d;
            d = c;
            c = rotateLeft(b, 30);
            b = a;
            a = temp;
        }
        h[0] += a;
        h[1] += b;
        h[2] += c;
        h[3] += d;
        h[4] += e;
    }

    const char *digits = "0123456789abcdef";
    std::string result;
    for (int i = 0; i < 5; i++)
        for (int shift = 28; shift >= 0; shift -= 4)
            result += digits[(h[i] >> shift) & 0xF];
    return result;
}

std::string Hasher::hashObject(const std::string &type, const std::string &content)
{
    std::string data = type + " " + std::to_string(content.size());
    data += '\0';
    data += content;
    return sha1(data);
}

std::string Hasher::hashBlob(const std::string &content) const
{
    return hashObject("blob", content);
}

std::string Hasher::hashCommit(const Commit &commit) const
{
    std::string content = "parent " + commit.getParentHash() + "\n";
    MyArrayList<std::string> paths = commit.getFiles().keys();
    for (int i = 0; i < paths.size(); i++)
    {
        TrackedFile *file = commit.getFiles().find(paths.get(i));
        content += "file " + file->getPath() + " " + file->getHash() + "\n";
    }
    content += "author " + commit.getAuthorName() + " <" + commit.getAuthorEmail() + ">\n";
    content += "timestamp " + std::to_string(commit.getTimestamp()) + "\n";
    content += "message " + commit.getMessage() + "\n";
    return hashObject("commit", content);
}
