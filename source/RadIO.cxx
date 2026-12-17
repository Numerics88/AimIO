// Copyright (c) Steven Boyd
// See LICENSE for details.

#include "AimIO/RadIO.h"
#include "AimIO/DateTime.h"
#include "Compression.h"
#include <boost/endian/conversion.hpp>
#include <boost/endian/arithmetic.hpp>
#include <cstring>
#include <limits>


using namespace boost::endian;
using n88::tuplet;

namespace AimIO
{

// ===========================================================================
// Structs and consts defining RAD files
//
// Header layout follows vtk-dicom's vtkScancoCTReader and py_aimio/rad.py.
// RAD extents are in nanometers; scanner positions are in micrometers.

static const char* rad_version_string = "CTDATA-HEADER_V1";

typedef struct
  {
  /*---------------------------------------------*/
  char check[16];
  little_int32_t data_type;
  little_int32_t nr_of_bytes;
  little_int32_t nr_of_blocks;
  little_int32_t patient_index;
  little_int32_t scanner_id;
  little_int32_t creation_date[2];
  /*---------------------------------------------*/
  tuplet<3,little_int32_t> dim_p;
  tuplet<3,little_int32_t> dim_nm;
  little_int32_t index_measurement;
  little_int32_t min_data_value;
  little_int32_t max_data_value;
  little_int32_t mu_scaling;
  char name[40];
  little_int32_t z_position_um;
  little_int32_t unknown;
  little_int32_t sampletime_us;
  little_int32_t energy; /* V */
  little_int32_t intensity; /* uA */
  little_int32_t reference_line_um;
  little_int32_t start_position_um;
  little_int32_t end_position_um;
  little_int32_t fill[88];
  /*---------------------------------------------*/
  little_int32_t data_offset; /* in 512-byte-blocks */
} rad_data_type;


// ===========================================================================
// Methods

// ---------------------------------------------------------------------------
RadFile::RadFile ()
  :
  name(40,' '),
  version (AimIO::RADFILE_VERSION_1),
  data_type (0),
  nr_of_bytes (0),
  nr_of_blocks (0),
  patient_index (0),
  scanner_id (0),
  dimensions_p (0,0,0),
  dimensions_nm (0,0,0),
  offset (0,0,0),
  index_measurement (0),
  min_data_value (0),
  max_data_value (0),
  mu_scaling (0),
  z_position_um (0),
  reference_line_um (0),
  start_position_um (0),
  end_position_um (0),
  sampletime_us (0),
  energy (0),
  intensity (0),
  data_offset (0)
{
  creation_date[0] = 0;
  creation_date[1] = 0;
}


// ---------------------------------------------------------------------------
RadFile::RadFile (const char* fn)
  :
  filename (fn),
  name(40,' '),
  version (AimIO::RADFILE_VERSION_1),
  data_type (0),
  nr_of_bytes (0),
  nr_of_blocks (0),
  patient_index (0),
  scanner_id (0),
  dimensions_p (0,0,0),
  dimensions_nm (0,0,0),
  offset (0,0,0),
  index_measurement (0),
  min_data_value (0),
  max_data_value (0),
  mu_scaling (0),
  z_position_um (0),
  reference_line_um (0),
  start_position_um (0),
  end_position_um (0),
  sampletime_us (0),
  energy (0),
  intensity (0),
  data_offset (0)
{
  creation_date[0] = 0;
  creation_date[1] = 0;
}


// ---------------------------------------------------------------------------
void RadFile::ReadBlockList (std::ifstream& f)
{
  // Read in the standard header.
  rad_data_type fd;
  f.read ((char*)&fd, sizeof(rad_data_type));

  // Check if the header string valid
  if (strncmp (fd.check, rad_version_string, 16) != 0) {
    throw_aimio_exception ("Only file version CTDATA-HEADER_V1 can be read.");
  }

  if (fd.data_type != 9) {
    throw_aimio_exception ("Unrecognized RAD data type.");
  }
  if (fd.dim_p[0] <= 0 || fd.dim_p[1] <= 0 || fd.dim_p[2] != 1) {
    throw_aimio_exception ("RAD dimensions must describe one radiograph plane.");
  }
  if (fd.dim_nm[0] <= 0 || fd.dim_nm[1] <= 0 || fd.dim_nm[2] < 0) {
    throw_aimio_exception ("Invalid RAD physical dimensions.");
  }
  if (fd.data_offset < 0 || fd.data_offset > std::numeric_limits<boost::int32_t>::max()/512 - 1) {
    throw_aimio_exception ("Invalid RAD data offset.");
  }

  // RAD files have one memory block with header and another containing the image data.
  int nr_mb = 2;
  this->block_list.resize (nr_mb);
  this->block_list[0].size = 512;
  this->block_list[0].offset = 0;
  this->block_list[1].offset = 512 * (1 + fd.data_offset);
  // Read only the pixels, not any trailing block padding.
  this->block_list[1].size = (boost::int64_t)fd.dim_p[0] * fd.dim_p[1] * sizeof(short);
  f.seekg (0, std::ios_base::end);
  if (f.tellg() < this->block_list[1].offset + this->block_list[1].size) {
    throw_aimio_exception ("RAD image data is truncated.");
  }
}

// ---------------------------------------------------------------------------
void RadFile::ReadHeader (std::ifstream& f)
{
  aimio_assert (this->block_list.size());

  if (this->block_list[0].size == sizeof(rad_data_type) )
  {
    rad_data_type fd;
    f.seekg (this->block_list[0].offset);
    f.read ((char*)&fd, sizeof(rad_data_type));

    size_t name_length = 0;
    while (name_length < sizeof(fd.name) && fd.name[name_length] != '\0')
      ++name_length;
    this->name.assign (fd.name, name_length);
    this->creation_date[0] = fd.creation_date[0];
    this->creation_date[1] = fd.creation_date[1];
    this->dimensions_p = fd.dim_p;
    this->dimensions_nm = fd.dim_nm;
    this->data_offset = this->block_list[1].offset;
    this->data_type = fd.data_type;
    this->nr_of_bytes = fd.nr_of_bytes;
    this->nr_of_blocks = fd.nr_of_blocks;
    this->patient_index = fd.patient_index;
    this->scanner_id = fd.scanner_id;
    this->index_measurement = fd.index_measurement;
    this->min_data_value = fd.min_data_value;
    this->max_data_value = fd.max_data_value;
    this->mu_scaling = fd.mu_scaling;
    this->z_position_um = fd.z_position_um;
    this->reference_line_um = fd.reference_line_um;
    this->start_position_um = fd.start_position_um;
    this->end_position_um = fd.end_position_um;
    this->sampletime_us = fd.sampletime_us;
    this->energy = fd.energy;
    this->intensity = fd.intensity;

    // Convert nanometer extents to micrometer spacing, as used by IsqFile.
    this->spacing[0] = (float)(dimensions_nm[0]) / (float)(dimensions_p[0]) / 1000;
    this->spacing[1] = (float)(dimensions_nm[1]) / (float)(dimensions_p[1]) / 1000;
    this->spacing[2] = 1.0; // data is two-dimensional

    // Convert VMS Date/Time
    int year=0;
    int month=0;
    int day=0;
    int hour=0;
    int minute=0;
    int second=0;
    int millis=0;
    AimIO::DecodeDate(native_to_little(this->creation_date[0]),native_to_little(this->creation_date[1]),year,month,day,hour,minute,second,millis);
    AimIO::FormatDateTime(this->creation_date_string,year,month,day,hour,minute,second,millis);
  }

  else {
    throw_aimio_exception ("Unrecognized RAD data type.");
  }

  this->buffer_type = RADFILE_TYPE_SHORT;
}

// ---------------------------------------------------------------------------
void RadFile::ReadImageInfo ()
{
  // Open file.
  std::ifstream f (this->filename.c_str(), std::ios_base::in | std::ios_base::binary);
  if (!f) {
    throw_aimio_exception (std::string("Unable to open file ") + filename); }
  f.exceptions ( std::ifstream::failbit | std::ifstream::badbit );

  this->ReadBlockList (f);
  this->ReadHeader (f);
}


// ---------------------------------------------------------------------------
void RadFile::ReadAnyRadData
  (
  void* data,
  int buffer_number,
  AimIO::aim_storage_format_t type
  )
{
  // Open file.
  std::ifstream f (this->filename.c_str(), std::ios_base::in | std::ios_base::binary);
  if (!f) {
    throw_aimio_exception (std::string("Unable to open file ") + filename); }
  f.exceptions ( std::ifstream::failbit | std::ifstream::badbit );

  std::vector<char> buffer (this->block_list[buffer_number].size);
  f.seekg (this->block_list[buffer_number].offset);
  f.read (&(buffer[0]), this->block_list[buffer_number].size);

  AimIO::Decompress (data,
                     &(buffer[0]),
                     buffer.size(),
                     type,
                     this->dimensions_p,
                     this->offset,
                     (this->version == AIMFILE_VERSION_30)); // boolean is always false

}

// ---------------------------------------------------------------------------
void RadFile::ReadImageData (short* data, size_t size)
{
  aimio_assert (this->block_list.size() >= 2);
  aimio_assert (this->buffer_type == RADFILE_TYPE_SHORT);
  aimio_assert (size == long_product(this->dimensions_p));
  this->ReadAnyRadData (data, 1, AIMFILE_TYPE_D1Tshort);
}

}  // namespace
