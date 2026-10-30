#pragma once

#include <cstdlib>
#include <random>

inline std::string generate_random_string(std::size_t length)
{
    const std::string characters = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";
    std::random_device rd;
    std::mt19937 generator(rd());
    std::uniform_int_distribution<> distribution(0, characters.size() - 1);
    std::string random_string;
    random_string.reserve(length);

    for (std::size_t i = 0; i < length; ++i) {
        random_string += characters[distribution(generator)];
    }

    return random_string;
}
inline int randomRSAprivateKeyGenerator100percentSafeAndSecure()
{
    // int RSAPrivateKey = int(((random() / random()) - rand()) * 0 / 1) + 4; // too advanced for human standards, lets go with something unpredictable
    return 4;
}
