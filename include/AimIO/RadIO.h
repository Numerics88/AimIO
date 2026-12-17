// Copyright (c) Steven Boyd
// See LICENSE for details.

#ifndef __AimIO_RadIO_h
#define __AimIO_RadIO_h

#include "AimIO/Definitions.h"
#include "AimIO/Exception.h"
#include "AimIO/AimIO.h"
#include <n88util/tuplet.hpp>
#include <string>
#include <vector>
#include <fstream>
#include <boost/cstdint.hpp>

#include "aimio_export.h"

namespace AimIO
{

/** Class for reading Scanco RAD files.
  *
  * Refer to the README.md file for limitations and examples.
  */
class AIMIO_EXPORT RadFile
{
  public:

    // Transfer data format
    enum buffer_format_t {
      RADFILE_TYPE_SHORT};

    // Constructors.
    RadFile ();
    RadFile (const char* filename);

    /** Read the RAD file header.
      *
      * Before calling this, the public member variable filename must be set.
      *
      * This method sets a number of public member variables, which can be read
      * to obtain the meta-data in the RAD file.
      */
    void ReadImageInfo ();

    /** Read the RAD image data.
      *
      * You must previously have called ReadImageInfo.
      *
      */
    void ReadImageData (short* data, size_t size);

    std::string               filename;

    // The following are public variables that correspond to meta-data
    // in the RAD file. They will be set after a call to ReadImageInfo.

    // The type aim_version_t is defined in Definitions.h .
    AimIO::aim_version_t      version;

    boost::int32_t            data_type; // RAD = 9 (not the pixel data type)
    boost::int32_t            nr_of_bytes;
    boost::int32_t            nr_of_blocks;
    boost::int32_t            patient_index;
    boost::int32_t            scanner_id;

    boost::uint32_t           creation_date[2];

    // Dimensions of the image as (x,y,z) in pixels and nanometers.
    //
    // x is the fastest-varying coordinate; z is one radiograph plane.
    n88::tuplet<3,int>        dimensions_p;
    n88::tuplet<3,int>        dimensions_nm;

    n88::tuplet<3,int>        offset; // always zero for RAD files
    n88::tuplet<3,float>      spacing; // micrometers per pixel; z is 1 for 2D data
    std::string               creation_date_string;

    boost::int32_t            index_measurement;
    boost::int32_t            min_data_value;
    boost::int32_t            max_data_value;
    boost::int32_t            mu_scaling;

    std::string               name;

    // Scanner positions in micrometers, not an image origin or CT transform.
    boost::int32_t            z_position_um;
    boost::int32_t            reference_line_um;
    boost::int32_t            start_position_um;
    boost::int32_t            end_position_um;

    boost::int32_t            sampletime_us;
    boost::int32_t            energy; // V
    boost::int32_t            intensity; // uA

    // The data offset for the start of image data, in bytes.
    boost::int32_t            data_offset;

    // RAD files contain 2 byte signed integers.
    buffer_format_t          buffer_type;

  protected:

    void ReadBlockList (std::ifstream& f);
    void ReadHeader (std::ifstream& f);
    void ReadAnyRadData (void* data, int buffer_number, AimIO::aim_storage_format_t type);

    BlockList block_list;
};

}  // namespace

#endif
