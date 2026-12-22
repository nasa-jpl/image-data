#include "pgm_data.h"

#include <cctype>
#include <fstream>
#include <stdexcept>


namespace rsvp
{
    namespace
    {
        // Converts a header number to an int. A value that is not a number,
        // or does not fit, is malformed input, so it is reported with a
        // std::runtime_error like the other header errors, rather than
        // letting std::stoi's std::invalid_argument or std::out_of_range
        // escape the reader.
        int parse_header_int(const std::string &filename,
                             const char *field,
                             const std::string &value)
        {
            try
            {
                return std::stoi(value);
            }
            catch (const std::logic_error &)
            {
                throw std::runtime_error("Invalid PGM file " + filename +
                                         ": " + field + " is `" + value +
                                         "`, not a number");
            }
        }
    } // namespace

    std::shared_ptr<PGMData> PGMData::read_pgm(const std::string &filename)
    {
        std::ifstream pgm_file(filename, std::ios::binary);

        // If we failed to open the file, abort
        if (!pgm_file.is_open())
        {
            throw std::runtime_error("Unable to open pgm file: " + filename);
        }

        // Get the first space-separated token in the file
        std::string magic_number;
        pgm_file >> magic_number;

        if (magic_number != "P5")
        {
            throw std::runtime_error("Invalid PGM file: First bytes were `" +
                                     magic_number + "`, not `P5`!");
        }

        // Get the width, height, and maximum value, ignoring any any comment
        // lines
        std::string token;
        std::vector<std::string> tokens;

        while (tokens.size() < 3)
        {
            if (!(pgm_file >> token))
            {
                throw std::runtime_error("Invalid PGM file " + filename +
                                         ": File ends before its header does");
            }

            // Ignore anything from a # to the next newline
            if (token.find('#') == 0)
            {
                std::getline(pgm_file, token);
                continue;
            }
            else
            {
                tokens.push_back(token);
            }
        }

        std::shared_ptr<PGMData> result(new PGMData());
        result->width = parse_header_int(filename, "width", tokens[0]);
        result->height = parse_header_int(filename, "height", tokens[1]);
        result->maximum_value =
            parse_header_int(filename, "maximum value", tokens[2]);
        result->pixel_byte_count = (result->maximum_value < 256) ? 1 : 2;

        // We're now past the region of potential comments, so strip off
        // a single whitespace character
        int should_be_whitespace = pgm_file.get();

        if (!isspace(should_be_whitespace))
        {
            throw std::runtime_error("Invalid PGM file");
        }

        const size_t data_size = static_cast<size_t>(result->height) *
            result->width * result->pixel_byte_count;

        // Left uninitialized, since the read fills all of it or the file is
        // rejected
        result->pixels = std::unique_ptr<uint8_t[]>(new uint8_t[data_size]);
        pgm_file.read(reinterpret_cast<char *>(result->pixels.get()),
                      static_cast<std::streamsize>(data_size));

        if (static_cast<size_t>(pgm_file.gcount()) != data_size)
        {
            throw std::runtime_error(filename +
                                     ": File ends before its pixels do");
        }

        return result;
    }
}
