#include "lib.h"

void *my_memset(void *s, uint8_t c, size_t n)
{
    char *ptr = (char *)s;
    while (n--) {
        *ptr = c;
        ptr++;
    }
    return s;
}

int min(int a, int b)
{
    return (a < b) ? a : b;
}
int max(int a, int b)
{
    return (a > b) ? a : b;
}


uint8_t convert_string_to_fit(char *dest, char *str, uint8_t height, uint8_t width, uint8_t x, uint8_t y, uint8_t keepX, uint8_t spaceX, uint8_t spaceY)
{
    uint8_t start = x;
    
    char *last_space_str = NULL;
    char *last_space_dest = NULL;

    while (*str) {
        if (x >= width) {
            if (!last_space_str) {
                // Error: A single word is wider than the entire display width
                return 1;
            }

            // Replace the space in the destination buffer with a newline
            *last_space_dest = '\n';
            
            // Reset the X coordinate based on keepX flag
            x = keepX ? start : 0;
            
            y += spaceY;
            if (y >= height) {
                return 1; // Out of vertical bounds
            }

            str = last_space_str + 1;
            dest = last_space_dest + 1;

            // Reset our space trackers for the new line
            last_space_str = NULL;
            last_space_dest = NULL;
            
            continue;
        }   

        if (y >= height) {
            return 1; // Out of vertical bounds
        }

        // Keep track of where the last space was
        if (*str == ' ') {
            last_space_str = (char*)str;
            last_space_dest = dest;
        }

        *dest = *str;

        str++;
        dest++;
        x += spaceX;
    }
    
    *dest = '\0';
    
    return 0;
}