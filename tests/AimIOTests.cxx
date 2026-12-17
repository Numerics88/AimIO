// Copyright (c) Eric Nodwell
// See LICENSE for details.

#include "AimIO/AimIO.h"
#include "AimIO/IsqIO.h"
#include "AimIO/RadIO.h"
#include <boost/endian/arithmetic.hpp>
#include <cstring>

#include <gtest/gtest.h>
#define BOOST_FILESYSTEM_VERSION 3
#include <boost/filesystem.hpp>

using n88::tuplet;

char* test_dir = 0;

const char* TEST_AIM_LOG =
"!\n"
"! Processing Log\n"
"!\n"
"!-------------------------------------------------------------------------------\n"
"Created by                    ISQ_TO_AIM (IPL)                                  \n"
"Time                          13-MAY-2016 12:15:48.35                           \n"
"Original file                 dk0:[xtremect2.data.00000984.00004818]d0004808.isq;\n"
"Original Creation-Date        12-MAY-2016 14:17:12.96                           \n"
"Orig-ISQ-Dim-p                                   2304       2304        168\n"
"Orig-ISQ-Dim-um                                139852     139852      10197\n"
"!-------------------------------------------------------------------------------\n"
"Patient Name                  CAMOS_0709                                        \n"
"Index Patient                                     984\n"
"Index Measurement                                4818\n"
"!-------------------------------------------------------------------------------\n"
"Site                                               38\n"
"Scanner ID                                       3401\n"
"Scanner type                                        9\n"
"Position Slice 1 [um]                          171479\n"
"No. samples                                      2304\n"
"No. projections per 180                           900\n"
"Scan Distance [um]                             139852\n"
"Integration time [us]                           43000\n"
"Reference line [um]                            148979\n"
"Reconstruction-Alg.                                 3\n"
"Energy [V]                                      68000\n"
"Intensity [uA]                                   1470\n"
"Angle-Offset [mdeg]                                 0\n"
"Default-Eval                                      112\n"
"!-------------------------------------------------------------------------------\n"
"Mu_Scaling                                       8192\n"
"Calibration Data              68 kVp, BH: 200 mg HA/ccm, Scaling 8192, 0.2 CU   \n"
"Calib. default unit type      2 (Density)                                       \n"
"Density: unit                 mg HA/ccm                                         \n"
"Density: slope                         1.66252405e+03\n"
"Density: intercept                    -3.98609009e+02\n"
"HU: mu water                                  0.23660\n"
"!-------------------------------------------------------------------------------\n"
"Parameter name                Linear Attenuation                                \n"
"Parameter units               [1/cm]                                            \n"
"Minimum value                                -0.13696\n"
"Maximum value                                 1.05774\n"
"Average value                                 0.29759\n"
"Standard deviation                            0.14680\n"
"Scaled by factor                                 8192\n"
"Minimum data value                        -1122.00000\n"
"Maximum data value                         8665.00000\n"
"Average data value                         2437.83130\n"
"Standard data deviation                    1202.55200\n"
"!-------------------------------------------------------------------------------\n";

const char* TEST_GAUSS_LOG =
"!\n"
"! Processing Log\n"
"!\n"
"!-------------------------------------------------------------------------------\n"
"Created by                    ISQ_TO_AIM (IPL)                                  \n"
"Time                          13-MAY-2016 12:15:48.35                           \n"
"Original file                 dk0:[xtremect2.data.00000984.00004818]d0004808.isq;\n"
"Original Creation-Date        12-MAY-2016 14:17:12.96                           \n"
"Orig-ISQ-Dim-p                                   2304       2304        168\n"
"Orig-ISQ-Dim-um                                139852     139852      10197\n"
"!-------------------------------------------------------------------------------\n"
"Patient Name                  CAMOS_0709                                        \n"
"Index Patient                                     984\n"
"Index Measurement                                4818\n"
"!-------------------------------------------------------------------------------\n"
"Site                                               38\n"
"Scanner ID                                       3401\n"
"Scanner type                                        9\n"
"Position Slice 1 [um]                          171479\n"
"No. samples                                      2304\n"
"No. projections per 180                           900\n"
"Scan Distance [um]                             139852\n"
"Integration time [us]                           43000\n"
"Reference line [um]                            148979\n"
"Reconstruction-Alg.                                 3\n"
"Energy [V]                                      68000\n"
"Intensity [uA]                                   1470\n"
"Angle-Offset [mdeg]                                 0\n"
"Default-Eval                                      112\n"
"!-------------------------------------------------------------------------------\n"
"Mu_Scaling                                       8192\n"
"Calibration Data              68 kVp, BH: 200 mg HA/ccm, Scaling 8192, 0.2 CU   \n"
"Calib. default unit type      2 (Density)                                       \n"
"Density: unit                 mg HA/ccm                                         \n"
"Density: slope                         1.66252405e+03\n"
"Density: intercept                    -3.98609009e+02\n"
"HU: mu water                                  0.23660\n"
"!-------------------------------------------------------------------------------\n"
"Parameter (before) name       Linear Attenuation                                \n"
"Parameter units               [1/cm]                                            \n"
"Minimum value                                -0.13696\n"
"Maximum value                                 1.05774\n"
"Average value                                 0.29759\n"
"Standard deviation                            0.14680\n"
"Scaled by factor                                 8192\n"
"Minimum data value                        -1122.00000\n"
"Maximum data value                         8665.00000\n"
"Average data value                         2437.83130\n"
"Standard data deviation                    1202.55200\n"
"!-------------------------------------------------------------------------------\n"
"Procedure:                    D3P_SupGaussLowPass()                             \n"
"! \n"
"sigma                                         0.80000\n"
"support                                             2\n"
"! \n"
"Parameter name                Linear Attenuation                                \n"
"Parameter units               [1/cm]                                            \n"
"Minimum value                                 0.00574\n"
"Maximum value                                 0.91125\n"
"Average value                                 0.29747\n"
"Standard deviation                            0.12354\n"
"Scaled by factor                           8192.00000\n"
"Minimum data value                           47.00000\n"
"Maximum data value                         7465.00000\n"
"Average data value                         2436.83838\n"
"Standard data deviation                    1012.01801\n"
"!-------------------------------------------------------------------------------\n";


// Create a test fixture class.
class AimIOTests : public ::testing::Test
{};

// --------------------------------------------------------------------
// test implementations

TEST_F (AimIOTests, WriteImage_Padding)
{
  AimIO::aim_version_t versions[2] = {AimIO::AIMFILE_VERSION_20, AimIO::AIMFILE_VERSION_30};
  for (int v=0; v<2; ++v)
  {
    AimIO::AimFile writer;
    writer.filename = "test_padding.aim";
    writer.version = versions[v];
    writer.aim_type = AimIO::AIMFILE_TYPE_D1Tchar;
    writer.position = tuplet<3,int>(3,4,5);
    writer.dimensions = tuplet<3,int>(8,4,2);
    writer.element_size = tuplet<3,float>(0.125,0.125,0.125);
    writer.processing_log = "Padding test\n";
    size_t N = long_product(writer.dimensions);
    std::vector<char> data (N);
    for (size_t i=0; i<N; ++i)
    {
      data[i] = i;
    }

    // Check an unaligned file, then an exactly aligned file.
    for (int aligned=0; aligned<2; ++aligned)
    {
      writer.WriteImageData (data.data());
      AimIO::AimFile reader;
      reader.filename = writer.filename;
      reader.ReadImageInfo();
      ASSERT_EQ (writer.version, reader.version);
      ASSERT_EQ (writer.aim_type, reader.aim_type);
      ASSERT_EQ (writer.position, reader.position);
      ASSERT_EQ (writer.dimensions, reader.dimensions);
      ASSERT_EQ (writer.offset, reader.offset);
      ASSERT_EQ (writer.element_size, reader.element_size);
      ASSERT_EQ (writer.processing_log, reader.processing_log);
      std::vector<char> data2 (N);
      reader.ReadImageData (data2.data(), N);
      ASSERT_EQ (data, data2);

      size_t data_end = reader.byte_offset + N;
      size_t padding = (512 - data_end % 512) % 512;
      if (aligned)
      {
        ASSERT_EQ (0, padding);
      }
      else
      {
        ASSERT_NE (0, padding);
      }
      ASSERT_EQ (data_end + padding, boost::filesystem::file_size(writer.filename));
      std::ifstream f (writer.filename.c_str(), std::ios_base::in | std::ios_base::binary);
      f.seekg (data_end);
      for (size_t i=0; i<padding; ++i)
      {
        ASSERT_EQ (0, f.get());
      }
      ASSERT_EQ (std::ifstream::traits_type::eof(), f.get());
      writer.processing_log.append (padding, ' ');
    }
  }
}


TEST_F (AimIOTests, ReadImage_V2_bincmp)
{
  boost::filesystem::path filename = boost::filesystem::path(test_dir) / "test_bincmp_v2.aim";

  AimIO::AimFile reader;
  reader.filename = filename.string();
  reader.ReadImageInfo();

  ASSERT_EQ (AimIO::AIMFILE_VERSION_20, reader.version);
  ASSERT_EQ (AimIO::AIMFILE_TYPE_D1TbinCmp, reader.aim_type);
  ASSERT_EQ (AimIO::AimFile::AIMFILE_TYPE_CHAR, reader.buffer_type);
  ASSERT_EQ ((tuplet<3,int>(195,212,50)), reader.position);
  ASSERT_EQ ((tuplet<3,int>(25,25,25)), reader.dimensions);
  ASSERT_EQ ((tuplet<3,int>(0,0,0)), reader.offset);
  ASSERT_EQ ((tuplet<3,int>(0,0,0)), reader.supdim);
  ASSERT_EQ ((tuplet<3,int>(0,0,0)), reader.suppos);
  ASSERT_EQ ((tuplet<3,int>(0,0,0)), reader.subdim);
  ASSERT_EQ ((tuplet<3,float>(0.034,0.034,0.034)), reader.element_size);
  ASSERT_EQ (1757, reader.byte_offset);
  // Just check length and first and last few characters of processing log.
  ASSERT_EQ (1596, reader.processing_log.size());
  ASSERT_EQ (std::string("!\n! "), reader.processing_log.substr(0,4));
  ASSERT_EQ (std::string("---\n"), reader.processing_log.substr(1592,4));

  size_t N = long_product(reader.dimensions);
  std::vector<char> data (N);
  reader.ReadImageData (data.data(), N);

  // Since it is a lot of data, just compare first and last rows.
  char first[25] = {127,127,127,127,127,127,127,127,127,127,127,127,127,127,127,127,127,127,0,0,0,0,0,0,0};
  char last[25] = {0,0,0,127,127,127,0,0,0,0,0,0,0,0,0,0,127,127,127,127,127,127,127,127,127};

  for (size_t i=0; i<25; ++i)
  {
    ASSERT_EQ (first[i], data[i]);
  }
  for (size_t i=0; i<25; ++i)
  {
    ASSERT_EQ (last[i], data[i+25*(25*25-1)]);
  }
}


TEST_F (AimIOTests, ReadImage_V3_bincmp)
{
  boost::filesystem::path filename = boost::filesystem::path(test_dir) / "test_bincmp_v3.aim";

  AimIO::AimFile reader;
  reader.filename = filename.string();
  reader.ReadImageInfo();

  ASSERT_EQ (AimIO::AIMFILE_VERSION_30, reader.version);
  ASSERT_EQ (AimIO::AIMFILE_TYPE_D1TbinCmp, reader.aim_type);
  ASSERT_EQ (AimIO::AimFile::AIMFILE_TYPE_CHAR, reader.buffer_type);
  ASSERT_EQ ((tuplet<3,int>(195,212,50)), reader.position);
  ASSERT_EQ ((tuplet<3,int>(25,25,25)), reader.dimensions);
  ASSERT_EQ ((tuplet<3,int>(0,0,0)), reader.offset);
  ASSERT_EQ ((tuplet<3,int>(0,0,0)), reader.supdim);
  ASSERT_EQ ((tuplet<3,int>(0,0,0)), reader.suppos);
  ASSERT_EQ ((tuplet<3,int>(0,0,0)), reader.subdim);
  ASSERT_EQ ((tuplet<3,float>(0.034,0.034,0.034)), reader.element_size);
  ASSERT_EQ (1877, reader.byte_offset);
  // Just check length and first and last few characters of processing log.
  ASSERT_EQ (1596, reader.processing_log.size());
  ASSERT_EQ (std::string("!\n! "), reader.processing_log.substr(0,4));
  ASSERT_EQ (std::string("---\n"), reader.processing_log.substr(1592,4));

  size_t N = long_product(reader.dimensions);
  std::vector<char> data (N);
  reader.ReadImageData (data.data(), N);

  // Since it is a lot of data, just compare first and last rows.
  char first[25] = {127,127,127,127,127,127,127,127,127,127,127,127,127,127,127,127,127,127,0,0,0,0,0,0,0};
  char last[25] = {0,0,0,127,127,127,0,0,0,0,0,0,0,0,0,0,127,127,127,127,127,127,127,127,127};

  for (size_t i=0; i<25; ++i)
  {
    ASSERT_EQ (first[i], data[i]);
  }
  for (size_t i=0; i<25; ++i)
  {
    ASSERT_EQ (last[i], data[i+25*(25*25-1)]);
  }
}


TEST_F (AimIOTests, CopyImage_V2_bincmp)
{
  boost::filesystem::path fin = boost::filesystem::path(test_dir) / "test_bincmp_v2.aim";
  AimIO::AimFile reader;
  reader.filename = fin.string();
  reader.ReadImageInfo();
  size_t N = long_product(reader.dimensions);
  std::vector<char> data (N);
  reader.ReadImageData (data.data(), N);

  const char* fcopy = "copy_of_test_bincmp_v2.aim";
  AimIO::AimFile writer;
  writer.filename = fcopy;

  writer.position = reader.position;
  writer.dimensions = reader.dimensions;
  writer.element_size = reader.element_size;
  writer.processing_log = reader.processing_log;
  writer.version = AimIO::AIMFILE_VERSION_20;

  writer.WriteImageData (data.data());

  // Now read in copied file and check everything.
  AimIO::AimFile reader2;
  reader2.filename = fcopy;
  reader2.ReadImageInfo();

  ASSERT_EQ (AimIO::AIMFILE_VERSION_20, reader2.version);
  ASSERT_EQ (AimIO::AIMFILE_TYPE_D1TbinCmp, reader2.aim_type);
  ASSERT_EQ (AimIO::AimFile::AIMFILE_TYPE_CHAR, reader2.buffer_type);
  ASSERT_EQ (reader.position, reader2.position);
  ASSERT_EQ (reader.dimensions, reader2.dimensions);
  ASSERT_EQ (reader.offset, reader2.offset);
  ASSERT_EQ (reader.supdim, reader2.supdim);
  ASSERT_EQ (reader.suppos, reader2.suppos);
  ASSERT_EQ (reader.subdim, reader2.subdim);
  ASSERT_EQ (reader.element_size, reader2.element_size);
  ASSERT_EQ (reader.processing_log.size(), reader2.processing_log.size());
  ASSERT_EQ (reader.processing_log, reader2.processing_log);
  ASSERT_EQ (reader.byte_offset, reader2.byte_offset);

  std::vector<char> data2 (N);
  reader2.ReadImageData (data2.data(), N);
  for (size_t i=0; i<N; ++i)
  {
    ASSERT_EQ (data[i], data2[i]);
  }
}


TEST_F (AimIOTests, CopyImage_V3_bincmp)
{
  boost::filesystem::path fin = boost::filesystem::path(test_dir) / "test_bincmp_v3.aim";
  AimIO::AimFile reader;
  reader.filename = fin.string();
  reader.ReadImageInfo();
  size_t N = long_product(reader.dimensions);
  std::vector<char> data (N);
  reader.ReadImageData (data.data(), N);

  const char* fcopy = "copy_of_test_bincmp_v3.aim";
  AimIO::AimFile writer;
  writer.filename = fcopy;

  writer.position = reader.position;
  writer.dimensions = reader.dimensions;
  writer.element_size = reader.element_size;
  writer.processing_log = reader.processing_log;
  writer.version = AimIO::AIMFILE_VERSION_30;

  writer.WriteImageData (data.data());

  // Now read in copied file and check everything.
  AimIO::AimFile reader2;
  reader2.filename = fcopy;
  reader2.ReadImageInfo();

  ASSERT_EQ (AimIO::AIMFILE_VERSION_30, reader2.version);
  ASSERT_EQ (AimIO::AIMFILE_TYPE_D1TbinCmp, reader2.aim_type);
  ASSERT_EQ (AimIO::AimFile::AIMFILE_TYPE_CHAR, reader2.buffer_type);
  ASSERT_EQ (reader.position, reader2.position);
  ASSERT_EQ (reader.dimensions, reader2.dimensions);
  ASSERT_EQ (reader.offset, reader2.offset);
  ASSERT_EQ (reader.supdim, reader2.supdim);
  ASSERT_EQ (reader.suppos, reader2.suppos);
  ASSERT_EQ (reader.subdim, reader2.subdim);
  ASSERT_EQ (reader.element_size, reader2.element_size);
  ASSERT_EQ (reader.processing_log.size(), reader2.processing_log.size());
  ASSERT_EQ (reader.processing_log, reader2.processing_log);
  ASSERT_EQ (reader.byte_offset, reader2.byte_offset);

  std::vector<char> data2 (N);
  reader2.ReadImageData (data2.data(), N);
  for (size_t i=0; i<N; ++i)
  {
    ASSERT_EQ (data[i], data2[i]);
  }
}


TEST_F (AimIOTests, ReadImage_V2_short)
{
  boost::filesystem::path filename = boost::filesystem::path(test_dir) / "test_short_v2.aim";

  AimIO::AimFile reader;
  reader.filename = filename.string();
  reader.ReadImageInfo();

  ASSERT_EQ (AimIO::AIMFILE_VERSION_20, reader.version);
  ASSERT_EQ (AimIO::AIMFILE_TYPE_D1Tshort, reader.aim_type);
  ASSERT_EQ (AimIO::AimFile::AIMFILE_TYPE_SHORT, reader.buffer_type);
  ASSERT_EQ ((tuplet<3,int>(995,895,0)), reader.position);
  ASSERT_EQ ((tuplet<3,int>(108,108,100)), reader.dimensions);
  ASSERT_EQ ((tuplet<3,int>(0,0,0)), reader.offset);
  ASSERT_EQ ((tuplet<3,int>(0,0,0)), reader.supdim);
  ASSERT_EQ ((tuplet<3,int>(0,0,0)), reader.suppos);
  ASSERT_EQ ((tuplet<3,int>(0,0,0)), reader.subdim);
  ASSERT_NEAR (0.0607, reader.element_size[0], 1E-5);
  ASSERT_NEAR (0.0607, reader.element_size[1], 1E-5);
  ASSERT_NEAR (0.0607, reader.element_size[2], 1E-5);
  ASSERT_EQ (3197, reader.byte_offset);
  ASSERT_EQ (std::string(TEST_AIM_LOG), reader.processing_log);

  size_t N = long_product(reader.dimensions);
  std::vector<short> data (N);
  reader.ReadImageData (data.data(), N);

  // Since it is a lot of data, just compare first and last 20 values.
  short first[20] = {3128,1964,989,1254,2227,2682,2954,2959,2468,1567,1081,1102,1690,1805,2151,2723,3098,3025,3828,5473};
  short last[20] = {2316,1719,934,1361,2243,2229,1767,1640,1805,2296,3352,4142,3551,2810,2257,1801,1800,2413,2665,2248};

  for (size_t i=0; i<20; ++i)
  {
    ASSERT_EQ (first[i], data[i]);
  }
  for (size_t i=0; i<20; ++i)
  {
    ASSERT_EQ (last[i], data[N-20+i]);
  }
}


TEST_F (AimIOTests, ReadImage_V3_short)
{
  boost::filesystem::path filename = boost::filesystem::path(test_dir) / "test_short_v3.aim";

  AimIO::AimFile reader;
  reader.filename = filename.string();
  reader.ReadImageInfo();

  ASSERT_EQ (AimIO::AIMFILE_VERSION_30, reader.version);
  ASSERT_EQ (AimIO::AIMFILE_TYPE_D1Tshort, reader.aim_type);
  ASSERT_EQ (AimIO::AimFile::AIMFILE_TYPE_SHORT, reader.buffer_type);
  ASSERT_EQ ((tuplet<3,int>(995,895,0)), reader.position);
  ASSERT_EQ ((tuplet<3,int>(108,108,100)), reader.dimensions);
  ASSERT_EQ ((tuplet<3,int>(0,0,0)), reader.offset);
  ASSERT_EQ ((tuplet<3,int>(0,0,0)), reader.supdim);
  ASSERT_EQ ((tuplet<3,int>(0,0,0)), reader.suppos);
  ASSERT_EQ ((tuplet<3,int>(0,0,0)), reader.subdim);
  ASSERT_NEAR (0.0607, reader.element_size[0], 1E-5);
  ASSERT_NEAR (0.0607, reader.element_size[1], 1E-5);
  ASSERT_NEAR (0.0607, reader.element_size[2], 1E-5);
  ASSERT_EQ (3317, reader.byte_offset);
  ASSERT_EQ (std::string(TEST_AIM_LOG), reader.processing_log);

  size_t N = long_product(reader.dimensions);
  std::vector<short> data (N);
  reader.ReadImageData (data.data(), N);

  // Since it is a lot of data, just compare first and last 20 values.
  short first[20] = {3128,1964,989,1254,2227,2682,2954,2959,2468,1567,1081,1102,1690,1805,2151,2723,3098,3025,3828,5473};
  short last[20] = {2316,1719,934,1361,2243,2229,1767,1640,1805,2296,3352,4142,3551,2810,2257,1801,1800,2413,2665,2248};

  for (size_t i=0; i<20; ++i)
  {
    ASSERT_EQ (first[i], data[i]);
  }
  for (size_t i=0; i<20; ++i)
  {
    ASSERT_EQ (last[i], data[N-20+i]);
  }
}


TEST_F (AimIOTests, CopyImage_V2_short)
{
  boost::filesystem::path filename = boost::filesystem::path(test_dir) / "test_short_v2.aim";

  AimIO::AimFile reader;
  reader.filename = filename.string();
  reader.ReadImageInfo();
  size_t N = long_product(reader.dimensions);
  std::vector<short> data (N);
  reader.ReadImageData (data.data(), N);

  const char* fcopy = "copy_of_test_short_v2.aim";
  AimIO::AimFile writer;
  writer.filename = fcopy;

  writer.position = reader.position;
  writer.dimensions = reader.dimensions;
  writer.element_size = reader.element_size;
  writer.processing_log = reader.processing_log;
  writer.version = AimIO::AIMFILE_VERSION_20;

  writer.WriteImageData (data.data());

  // Now read in copied file and check everything.
  AimIO::AimFile reader2;
  reader2.filename = fcopy;
  reader2.ReadImageInfo();

  ASSERT_EQ (AimIO::AIMFILE_VERSION_20, reader2.version);
  ASSERT_EQ (AimIO::AIMFILE_TYPE_D1Tshort, reader2.aim_type);
  ASSERT_EQ (AimIO::AimFile::AIMFILE_TYPE_SHORT, reader2.buffer_type);
  ASSERT_EQ (reader.position, reader2.position);
  ASSERT_EQ (reader.dimensions, reader2.dimensions);
  ASSERT_EQ (reader.offset, reader2.offset);
  ASSERT_EQ (reader.supdim, reader2.supdim);
  ASSERT_EQ (reader.suppos, reader2.suppos);
  ASSERT_EQ (reader.subdim, reader2.subdim);
  ASSERT_EQ (reader.element_size, reader2.element_size);
  ASSERT_EQ (reader.processing_log, reader2.processing_log);
  ASSERT_EQ (reader.byte_offset, reader2.byte_offset);

  std::vector<short> data2 (N);
  reader.ReadImageData (data2.data(), N);

  for (size_t i=0; i<N; ++i)
  {
    ASSERT_EQ (data[i], data2[i]);
  }
}


TEST_F (AimIOTests, CopyImage_V3_short)
{
  boost::filesystem::path filename = boost::filesystem::path(test_dir) / "test_short_v3.aim";

  AimIO::AimFile reader;
  reader.filename = filename.string();
  reader.ReadImageInfo();
  size_t N = long_product(reader.dimensions);
  std::vector<short> data (N);
  reader.ReadImageData (data.data(), N);

  const char* fcopy = "copy_of_test_short_v3.aim";
  AimIO::AimFile writer;
  writer.filename = fcopy;

  writer.position = reader.position;
  writer.dimensions = reader.dimensions;
  writer.element_size = reader.element_size;
  writer.processing_log = reader.processing_log;
  writer.version = AimIO::AIMFILE_VERSION_30;

  writer.WriteImageData (data.data());

  // Now read in copied file and check everything.
  AimIO::AimFile reader2;
  reader2.filename = fcopy;
  reader2.ReadImageInfo();

  ASSERT_EQ (AimIO::AIMFILE_VERSION_30, reader2.version);
  ASSERT_EQ (AimIO::AIMFILE_TYPE_D1Tshort, reader2.aim_type);
  ASSERT_EQ (AimIO::AimFile::AIMFILE_TYPE_SHORT, reader2.buffer_type);
  ASSERT_EQ (reader.position, reader2.position);
  ASSERT_EQ (reader.dimensions, reader2.dimensions);
  ASSERT_EQ (reader.offset, reader2.offset);
  ASSERT_EQ (reader.supdim, reader2.supdim);
  ASSERT_EQ (reader.suppos, reader2.suppos);
  ASSERT_EQ (reader.subdim, reader2.subdim);
  ASSERT_EQ (reader.element_size, reader2.element_size);
  ASSERT_EQ (reader.processing_log, reader2.processing_log);
  ASSERT_EQ (reader.byte_offset, reader2.byte_offset);

  std::vector<short> data2 (N);
  reader.ReadImageData (data2.data(), N);

  for (size_t i=0; i<N; ++i)
  {
    ASSERT_EQ (data[i], data2[i]);
  }
}


TEST_F (AimIOTests, ReadImage_V2_short_offset)
{
  boost::filesystem::path filename = boost::filesystem::path(test_dir) / "test_short_offset_v2.aim";

  AimIO::AimFile reader;
  reader.filename = filename.string();
  reader.ReadImageInfo();

  ASSERT_EQ (AimIO::AIMFILE_VERSION_20, reader.version);
  ASSERT_EQ (AimIO::AIMFILE_TYPE_D1Tshort, reader.aim_type);
  ASSERT_EQ (AimIO::AimFile::AIMFILE_TYPE_SHORT, reader.buffer_type);
  ASSERT_EQ ((tuplet<3,int>(995,895,0)), reader.position);
  ASSERT_EQ ((tuplet<3,int>(108,108,100)), reader.dimensions);
  ASSERT_EQ ((tuplet<3,int>(2,2,2)), reader.offset);
  ASSERT_EQ ((tuplet<3,int>(0,0,0)), reader.supdim);
  ASSERT_EQ ((tuplet<3,int>(0,0,0)), reader.suppos);
  ASSERT_EQ ((tuplet<3,int>(0,0,0)), reader.subdim);
  ASSERT_NEAR (0.0607, reader.element_size[0], 1E-5);
  ASSERT_NEAR (0.0607, reader.element_size[1], 1E-5);
  ASSERT_NEAR (0.0607, reader.element_size[2], 1E-5);
  ASSERT_EQ (4121, reader.byte_offset);
  ASSERT_EQ (std::string(TEST_GAUSS_LOG), reader.processing_log);

  size_t N = long_product(reader.dimensions);
  std::vector<short> data (N);
  reader.ReadImageData (data.data(), N);

  // Since it is a lot of data, just compare 20 values near middle
  size_t s = 589086;
  short sample[20] = {2047,2075,1944,1676,1513,1836,2452,2681,2422,2120,2101,2370,2902,3757,4662,5244,5269,4626,3575,2689};

  for (size_t i=0; i<20; ++i)
  {
    ASSERT_EQ (sample[i], data[s+i]);
  }
}


TEST_F (AimIOTests, ReadImage_V3_short_offset)
{
  boost::filesystem::path filename = boost::filesystem::path(test_dir) / "test_short_offset_v3.aim";

  AimIO::AimFile reader;
  reader.filename = filename.string();
  reader.ReadImageInfo();

  ASSERT_EQ (AimIO::AIMFILE_VERSION_30, reader.version);
  ASSERT_EQ (AimIO::AIMFILE_TYPE_D1Tshort, reader.aim_type);
  ASSERT_EQ (AimIO::AimFile::AIMFILE_TYPE_SHORT, reader.buffer_type);
  ASSERT_EQ ((tuplet<3,int>(995,895,0)), reader.position);
  ASSERT_EQ ((tuplet<3,int>(108,108,100)), reader.dimensions);
  ASSERT_EQ ((tuplet<3,int>(2,2,2)), reader.offset);
  ASSERT_EQ ((tuplet<3,int>(0,0,0)), reader.supdim);
  ASSERT_EQ ((tuplet<3,int>(0,0,0)), reader.suppos);
  ASSERT_EQ ((tuplet<3,int>(0,0,0)), reader.subdim);
  ASSERT_NEAR (0.0607, reader.element_size[0], 1E-5);
  ASSERT_NEAR (0.0607, reader.element_size[1], 1E-5);
  ASSERT_NEAR (0.0607, reader.element_size[2], 1E-5);
  ASSERT_EQ (4241, reader.byte_offset);
  ASSERT_EQ (std::string(TEST_GAUSS_LOG), reader.processing_log);

  size_t N = long_product(reader.dimensions);
  std::vector<short> data (N);
  reader.ReadImageData (data.data(), N);

  // Since it is a lot of data, just compare 20 values near middle
  size_t s = 589086;
  short sample[20] = {2047,2075,1944,1676,1513,1836,2452,2681,2422,2120,2101,2370,2902,3757,4662,5244,5269,4626,3575,2689};

  for (size_t i=0; i<20; ++i)
  {
    ASSERT_EQ (sample[i], data[s+i]);
  }
}


TEST_F (AimIOTests, CopyImage_V2_short_offset)
{
  boost::filesystem::path filename = boost::filesystem::path(test_dir) / "test_short_offset_v2.aim";

  AimIO::AimFile reader;
  reader.filename = filename.string();
  reader.ReadImageInfo();
  size_t N = long_product(reader.dimensions);
  std::vector<short> data (N);
  reader.ReadImageData (data.data(), N);

  const char* fcopy = "copy_of_test_short_offset_v2.aim";
  AimIO::AimFile writer;
  writer.filename = fcopy;

  writer.position = reader.position;
  writer.dimensions = reader.dimensions;
  writer.offset =reader.offset;
  writer.element_size = reader.element_size;
  writer.processing_log = reader.processing_log;
  writer.version = AimIO::AIMFILE_VERSION_20;

  writer.WriteImageData (data.data());

  // Now read in copied file and check everything.
  AimIO::AimFile reader2;
  reader2.filename = fcopy;
  reader2.ReadImageInfo();

  ASSERT_EQ (AimIO::AIMFILE_VERSION_20, reader2.version);
  ASSERT_EQ (AimIO::AIMFILE_TYPE_D1Tshort, reader2.aim_type);
  ASSERT_EQ (AimIO::AimFile::AIMFILE_TYPE_SHORT, reader2.buffer_type);
  ASSERT_EQ (reader.position, reader2.position);
  ASSERT_EQ (reader.dimensions, reader2.dimensions);
  ASSERT_EQ (reader.offset, reader2.offset);
  ASSERT_EQ (reader.supdim, reader2.supdim);
  ASSERT_EQ (reader.suppos, reader2.suppos);
  ASSERT_EQ (reader.subdim, reader2.subdim);
  ASSERT_EQ (reader.element_size, reader2.element_size);
  ASSERT_EQ (reader.processing_log, reader2.processing_log);
  ASSERT_EQ (reader.byte_offset, reader2.byte_offset);

  std::vector<short> data2 (N);
  reader.ReadImageData (data2.data(), N);

  for (size_t i=0; i<N; ++i)
  {
    ASSERT_EQ (data[i], data2[i]);
  }
}


TEST_F (AimIOTests, CopyImage_V3_short_offset)
{
  boost::filesystem::path filename = boost::filesystem::path(test_dir) / "test_short_offset_v3.aim";

  AimIO::AimFile reader;
  reader.filename = filename.string();
  reader.ReadImageInfo();
  size_t N = long_product(reader.dimensions);
  std::vector<short> data (N);
  reader.ReadImageData (data.data(), N);

  const char* fcopy = "copy_of_test_short_offset_v3.aim";
  AimIO::AimFile writer;
  writer.filename = fcopy;

  writer.position = reader.position;
  writer.dimensions = reader.dimensions;
  writer.offset =reader.offset;
  writer.element_size = reader.element_size;
  writer.processing_log = reader.processing_log;
  writer.version = AimIO::AIMFILE_VERSION_30;

  writer.WriteImageData (data.data());

  // Now read in copied file and check everything.
  AimIO::AimFile reader2;
  reader2.filename = fcopy;
  reader2.ReadImageInfo();

  ASSERT_EQ (AimIO::AIMFILE_VERSION_30, reader2.version);
  ASSERT_EQ (AimIO::AIMFILE_TYPE_D1Tshort, reader2.aim_type);
  ASSERT_EQ (AimIO::AimFile::AIMFILE_TYPE_SHORT, reader2.buffer_type);
  ASSERT_EQ (reader.position, reader2.position);
  ASSERT_EQ (reader.dimensions, reader2.dimensions);
  ASSERT_EQ (reader.offset, reader2.offset);
  ASSERT_EQ (reader.supdim, reader2.supdim);
  ASSERT_EQ (reader.suppos, reader2.suppos);
  ASSERT_EQ (reader.subdim, reader2.subdim);
  ASSERT_EQ (reader.element_size, reader2.element_size);
  ASSERT_EQ (reader.processing_log, reader2.processing_log);
  ASSERT_EQ (reader.byte_offset, reader2.byte_offset);

  std::vector<short> data2 (N);
  reader.ReadImageData (data2.data(), N);

  for (size_t i=0; i<N; ++i)
  {
    ASSERT_EQ (data[i], data2[i]);
  }
}


TEST_F (AimIOTests, ReadImage_V2_charcmp)
{
  boost::filesystem::path filename = boost::filesystem::path(test_dir) / "test_charcmp_v2.aim";

  AimIO::AimFile reader;
  reader.filename = filename.string();
  reader.ReadImageInfo();

  ASSERT_EQ (AimIO::AIMFILE_VERSION_20, reader.version);
  ASSERT_EQ (AimIO::AIMFILE_TYPE_D1TcharCmp, reader.aim_type);
  ASSERT_EQ (AimIO::AimFile::AIMFILE_TYPE_CHAR, reader.buffer_type);
  ASSERT_EQ ((tuplet<3,int>(998,898,3)), reader.position);
  ASSERT_EQ ((tuplet<3,int>(102,102,94)), reader.dimensions);
  ASSERT_EQ ((tuplet<3,int>(0,0,0)), reader.offset);
  ASSERT_EQ ((tuplet<3,int>(0,0,0)), reader.supdim);
  ASSERT_EQ ((tuplet<3,int>(0,0,0)), reader.suppos);
  ASSERT_EQ ((tuplet<3,int>(0,0,0)), reader.subdim);
  ASSERT_NEAR (0.0607, reader.element_size[0], 1E-5);
  ASSERT_NEAR (0.0607, reader.element_size[1], 1E-5);
  ASSERT_NEAR (0.0607, reader.element_size[2], 1E-5);
  ASSERT_EQ (7315, reader.byte_offset);
  // Skip checking processing log

  size_t N = long_product(reader.dimensions);
  std::vector<char> data (N);
  reader.ReadImageData (data.data(), N);

  // Since it is a lot of data, just compare first and last 20 values.
  short first[20] = {0,0,0,0,0,0,0,0,0,0,0,4,2,2,2,0,0,0,3,3};
  short last[20] = {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0};

  for (size_t i=0; i<20; ++i)
  {
    ASSERT_EQ (first[i], data[i]);
  }
  for (size_t i=0; i<20; ++i)
  {
    ASSERT_EQ (last[i], data[N-20+i]);
  }
}


TEST_F (AimIOTests, ReadImage_V3_charcmp)
{
  boost::filesystem::path filename = boost::filesystem::path(test_dir) / "test_charcmp_v3.aim";

  AimIO::AimFile reader;
  reader.filename = filename.string();
  reader.ReadImageInfo();

  ASSERT_EQ (AimIO::AIMFILE_VERSION_30, reader.version);
  ASSERT_EQ (AimIO::AIMFILE_TYPE_D1TcharCmp, reader.aim_type);
  ASSERT_EQ (AimIO::AimFile::AIMFILE_TYPE_CHAR, reader.buffer_type);
  ASSERT_EQ ((tuplet<3,int>(998,898,3)), reader.position);
  ASSERT_EQ ((tuplet<3,int>(102,102,94)), reader.dimensions);
  ASSERT_EQ ((tuplet<3,int>(0,0,0)), reader.offset);
  ASSERT_EQ ((tuplet<3,int>(0,0,0)), reader.supdim);
  ASSERT_EQ ((tuplet<3,int>(0,0,0)), reader.suppos);
  ASSERT_EQ ((tuplet<3,int>(0,0,0)), reader.subdim);
  ASSERT_NEAR (0.0607, reader.element_size[0], 1E-5);
  ASSERT_NEAR (0.0607, reader.element_size[1], 1E-5);
  ASSERT_NEAR (0.0607, reader.element_size[2], 1E-5);
  ASSERT_EQ (7435, reader.byte_offset);
  // Skip checking processing log

  size_t N = long_product(reader.dimensions);
  std::vector<char> data (N);
  reader.ReadImageData (data.data(), N);

  // Since it is a lot of data, just compare first and last 20 values.
  short first[20] = {0,0,0,0,0,0,0,0,0,0,0,4,2,2,2,0,0,0,3,3};
  short last[20] = {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0};

  for (size_t i=0; i<20; ++i)
  {
    ASSERT_EQ (first[i], data[i]);
  }
  for (size_t i=0; i<20; ++i)
  {
    ASSERT_EQ (last[i], data[N-20+i]);
  }
}


TEST_F (AimIOTests, CopyImage_V2_charcmp)
{
  boost::filesystem::path fin = boost::filesystem::path(test_dir) / "test_charcmp_v2.aim";
  AimIO::AimFile reader;
  reader.filename = fin.string();
  reader.ReadImageInfo();
  size_t N = long_product(reader.dimensions);
  std::vector<char> data (N);
  reader.ReadImageData (data.data(), N);

  const char* fcopy = "copy_of_test_charcmp_v2.aim";
  AimIO::AimFile writer;
  writer.filename = fcopy;

  writer.position = reader.position;
  writer.dimensions = reader.dimensions;
  writer.element_size = reader.element_size;
  writer.processing_log = reader.processing_log;
  writer.version = AimIO::AIMFILE_VERSION_20;

  writer.WriteImageData (data.data());

  // Now read in copied file and check everything.
  AimIO::AimFile reader2;
  reader2.filename = fcopy;
  reader2.ReadImageInfo();

  ASSERT_EQ (AimIO::AIMFILE_VERSION_20, reader2.version);
  ASSERT_EQ (AimIO::AIMFILE_TYPE_D1TcharCmp, reader2.aim_type);
  ASSERT_EQ (AimIO::AimFile::AIMFILE_TYPE_CHAR, reader2.buffer_type);
  ASSERT_EQ (reader.position, reader2.position);
  ASSERT_EQ (reader.dimensions, reader2.dimensions);
  ASSERT_EQ (reader.offset, reader2.offset);
  ASSERT_EQ (reader.supdim, reader2.supdim);
  ASSERT_EQ (reader.suppos, reader2.suppos);
  ASSERT_EQ (reader.subdim, reader2.subdim);
  ASSERT_EQ (reader.element_size, reader2.element_size);
  ASSERT_EQ (reader.processing_log.size(), reader2.processing_log.size());
  ASSERT_EQ (reader.processing_log, reader2.processing_log);
  ASSERT_EQ (reader.byte_offset, reader2.byte_offset);

  std::vector<char> data2 (N);
  reader2.ReadImageData (data2.data(), N);
  for (size_t i=0; i<N; ++i)
  {
    ASSERT_EQ (data[i], data2[i]);
  }
}

TEST_F (AimIOTests, CopyImage_V3_charcmp)
{
  boost::filesystem::path fin = boost::filesystem::path(test_dir) / "test_charcmp_v3.aim";
  AimIO::AimFile reader;
  reader.filename = fin.string();
  reader.ReadImageInfo();
  size_t N = long_product(reader.dimensions);
  std::vector<char> data (N);
  reader.ReadImageData (data.data(), N);

  const char* fcopy = "copy_of_test_charcmp_v3.aim";
  AimIO::AimFile writer;
  writer.filename = fcopy;

  writer.position = reader.position;
  writer.dimensions = reader.dimensions;
  writer.element_size = reader.element_size;
  writer.processing_log = reader.processing_log;
  writer.version = AimIO::AIMFILE_VERSION_30;

  writer.WriteImageData (data.data());

  // Now read in copied file and check everything.
  AimIO::AimFile reader2;
  reader2.filename = fcopy;
  reader2.ReadImageInfo();

  ASSERT_EQ (AimIO::AIMFILE_VERSION_30, reader2.version);
  ASSERT_EQ (AimIO::AIMFILE_TYPE_D1TcharCmp, reader2.aim_type);
  ASSERT_EQ (AimIO::AimFile::AIMFILE_TYPE_CHAR, reader2.buffer_type);
  ASSERT_EQ (reader.position, reader2.position);
  ASSERT_EQ (reader.dimensions, reader2.dimensions);
  ASSERT_EQ (reader.offset, reader2.offset);
  ASSERT_EQ (reader.supdim, reader2.supdim);
  ASSERT_EQ (reader.suppos, reader2.suppos);
  ASSERT_EQ (reader.subdim, reader2.subdim);
  ASSERT_EQ (reader.element_size, reader2.element_size);
  ASSERT_EQ (reader.processing_log.size(), reader2.processing_log.size());
  ASSERT_EQ (reader.processing_log, reader2.processing_log);
  ASSERT_EQ (reader.byte_offset, reader2.byte_offset);

  std::vector<char> data2 (N);
  reader2.ReadImageData (data2.data(), N);
  for (size_t i=0; i<N; ++i)
  {
    ASSERT_EQ (data[i], data2[i]);
  }
}

const char* TEST_CREATION_DATE = " 5-MAY-2025 11:20:49.35\n";

TEST_F (AimIOTests, ReadImage_ISQ)
{
  boost::filesystem::path filename = boost::filesystem::path(test_dir) / "test_e0001082.isq";

  AimIO::IsqFile reader;
  reader.filename = filename.string();
  reader.ReadImageInfo();

  ASSERT_EQ (AimIO::ISQFILE_VERSION_1, reader.version);
  ASSERT_EQ (3, reader.data_type);
  ASSERT_EQ (4684, reader.patient_index);
  ASSERT_EQ (23487, reader.index_measurement);
  ASSERT_EQ (3584, reader.data_offset);
  ASSERT_EQ ((tuplet<3,int>(2304,2304,8)), reader.dimensions_p);
  ASSERT_EQ ((tuplet<3,int>(139852,139852,485)), reader.dimensions_um);
  ASSERT_EQ (84938240, reader.nr_of_bytes);
  ASSERT_EQ (165895, reader.nr_of_blocks);
  ASSERT_EQ (3505, reader.scanner_id);
  ASSERT_NEAR (60, reader.slice_thickness_um, 1E-5);
  ASSERT_NEAR (60, reader.slice_increment_um, 1E-5);
  ASSERT_NEAR (60.7, reader.spacing[0], 1E-1); // pretty lenient!
  ASSERT_NEAR (60.7, reader.spacing[1], 1E-1); // pretty lenient!
  ASSERT_NEAR (60.7, reader.spacing[2], 1E-1); // pretty lenient!
  ASSERT_EQ (143586, reader.slice_1_pos_um);
  ASSERT_EQ (-2284, reader.min_data_value);
  ASSERT_EQ (10901, reader.max_data_value);
  ASSERT_EQ (8192, reader.mu_scaling);
  ASSERT_EQ (2304, reader.nr_of_samples);
  ASSERT_EQ (900, reader.nr_of_projections);
  ASSERT_EQ (139852, reader.scandist_um);
  ASSERT_EQ (9, reader.scanner_type);
  ASSERT_EQ (43000, reader.sampletime_us);
  ASSERT_EQ (4, reader.site);
  ASSERT_EQ (143586, reader.reference_line_um);
  ASSERT_EQ (3, reader.recon_alg);
  ASSERT_EQ (68000, reader.energy);
  ASSERT_EQ (1470, reader.intensity);
  ASSERT_EQ (0, reader.holder);
  ASSERT_EQ (AimIO::IsqFile::ISQFILE_TYPE_SHORT, reader.buffer_type);
  ASSERT_EQ (std::string(TEST_CREATION_DATE), reader.creation_date_string);
    
  size_t N = long_product(reader.dimensions_p);
  std::vector<short> data (N);
  reader.ReadImageData (data.data(), N);
  
  // Since it is a lot of data, just compare first and last 20 values.
  short first[20] = {0,0,0,0,0,0,0,0,34,-320,-188,-41,-276,-187,92,11,89,365,229,-32};
  short last[20] = {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0};

  int first_offset=1110; // looked for some non-zero values
  for (size_t i=0; i<20; ++i)
  {
    ASSERT_EQ (first[i], data[i+first_offset]);
    // std::cout << i << ": " << data[i+first_offset] << std::endl;
  }
  for (size_t i=0; i<20; ++i)
  {
    ASSERT_EQ (last[i], data[N-20+i]);
  }
  
}

TEST_F (AimIOTests, ReadImage_RAD)
{
  // Synthetic scout: no private scan is required by this test.
  const char* filename = "test_rad.rad";
  boost::endian::little_int32_t header[256] = {};
  std::memcpy (header, "CTDATA-HEADER_V1", 16);
  header[4] = 9;
  header[5] = 1536;
  header[6] = 3;
  header[7] = 1;
  header[8] = 2;
  header[11] = 3;
  header[12] = 2;
  header[13] = 1;
  header[14] = 180003;
  header[15] = 140006;
  header[17] = 3;
  header[18] = -32768;
  header[19] = 32767;
  header[20] = 4096;
  std::memcpy ((char*)header + 84, "Synthetic RAD", 14);
  header[31] = 125000;
  header[33] = 10000;
  header[34] = 68000;
  header[35] = 1470;
  header[36] = 123456;
  header[37] = 120000;
  header[38] = 130000;
  header[127] = 1;
  boost::endian::little_int16_t pixels[256] = {-32768,-1,0,1,256,32767};
  std::ofstream f (filename, std::ios_base::out | std::ios_base::binary);
  f.write ((char*)header, sizeof(header));
  f.write ((char*)pixels, sizeof(pixels));
  f.close();
  ASSERT_TRUE (f.good());

  AimIO::RadFile reader;
  reader.filename = filename;
  reader.ReadImageInfo();

  ASSERT_EQ (AimIO::RADFILE_VERSION_1, reader.version);
  ASSERT_EQ (9, reader.data_type);
  ASSERT_EQ (1, reader.patient_index);
  ASSERT_EQ (3, reader.index_measurement);
  ASSERT_EQ (1024, reader.data_offset);
  ASSERT_EQ ((tuplet<3,int>(3,2,1)), reader.dimensions_p);
  ASSERT_EQ ((tuplet<3,int>(180003,140006,0)), reader.dimensions_nm);
  ASSERT_EQ ((tuplet<3,int>(0,0,0)), reader.offset);
  ASSERT_EQ (1536, reader.nr_of_bytes);
  ASSERT_EQ (3, reader.nr_of_blocks);
  ASSERT_EQ (2, reader.scanner_id);
  ASSERT_NEAR (60.001, reader.spacing[0], 1E-5);
  ASSERT_NEAR (70.003, reader.spacing[1], 1E-5);
  ASSERT_EQ (1.0, reader.spacing[2]);
  ASSERT_EQ (-32768, reader.min_data_value);
  ASSERT_EQ (32767, reader.max_data_value);
  ASSERT_EQ (4096, reader.mu_scaling);
  ASSERT_EQ (125000, reader.z_position_um);
  ASSERT_EQ (10000, reader.sampletime_us);
  ASSERT_EQ (123456, reader.reference_line_um);
  ASSERT_EQ (120000, reader.start_position_um);
  ASSERT_EQ (130000, reader.end_position_um);
  ASSERT_EQ (68000, reader.energy);
  ASSERT_EQ (1470, reader.intensity);
  ASSERT_EQ (std::string("Synthetic RAD"), reader.name);
  ASSERT_EQ (AimIO::RadFile::RADFILE_TYPE_SHORT, reader.buffer_type);

  size_t N = long_product(reader.dimensions_p);
  std::vector<short> data (N);
  reader.ReadImageData (data.data(), N);

  short expected[6] = {-32768,-1,0,1,256,32767};
  for (size_t i=0; i<N; ++i)
  {
    ASSERT_EQ (expected[i], data[i]);
  }

  AimIO::RadFile reader2 (filename);
  reader2.ReadImageInfo();
  ASSERT_EQ (reader.reference_line_um, reader2.reference_line_um);
  boost::filesystem::remove (filename);
}

TEST_F (AimIOTests, ReadImage_RAD_InvalidHeader)
{
  const char* filename = "test_rad_invalid.rad";
  // Bad magic, file type, dimensions, physical extents and data offsets.
  int word[9] = {0,4,11,12,13,14,16,127,127};
  int value[9] = {0,3,0,-1,2,0,-1,-1,2147483647};
  for (size_t i=0; i<9; ++i)
  {
    boost::endian::little_int32_t header[128] = {};
    std::memcpy (header, "CTDATA-HEADER_V1", 16);
    header[4] = 9;
    header[11] = 1;
    header[12] = 1;
    header[13] = 1;
    header[14] = 60000;
    header[15] = 60000;
    header[word[i]] = value[i];
    std::ofstream f (filename, std::ios_base::out | std::ios_base::binary);
    f.write ((char*)header, sizeof(header));
    short pixel = 0;
    f.write ((char*)&pixel, sizeof(pixel));
    f.close();
    ASSERT_TRUE (f.good());

    AimIO::RadFile reader (filename);
    EXPECT_THROW (reader.ReadImageInfo(), AimIO::AimIOException) << "Case " << i;
  }
  boost::filesystem::remove (filename);
}

TEST_F (AimIOTests, ReadImage_RAD_Truncated)
{
  const char* filename = "test_rad_truncated.rad";
  boost::endian::little_int32_t header[128] = {};
  std::memcpy (header, "CTDATA-HEADER_V1", 16);
  header[4] = 9;
  header[11] = 1;
  header[12] = 1;
  header[13] = 1;
  header[14] = 60000;
  header[15] = 60000;
  boost::endian::little_int16_t pixel = -123;
  std::ofstream f (filename, std::ios_base::out | std::ios_base::binary);
  f.write ((char*)header, sizeof(header));
  f.write ((char*)&pixel, sizeof(pixel));
  f.close();
  ASSERT_TRUE (f.good());

  // A single pixel with no extra header or trailing padding.
  AimIO::RadFile reader (filename);
  reader.ReadImageInfo();
  short data = 0;
  reader.ReadImageData (&data, 1);
  ASSERT_EQ (-123, data);
  ASSERT_EQ (512, reader.data_offset);
  EXPECT_THROW (reader.ReadImageData (&data, 2), AimIO::AimIOException);

  boost::filesystem::resize_file (filename, 513);
  EXPECT_THROW (reader.ReadImageInfo(), AimIO::AimIOException);
  boost::filesystem::resize_file (filename, 511);
  EXPECT_THROW (reader.ReadImageInfo(), std::ifstream::failure);
  boost::filesystem::remove (filename);
  EXPECT_THROW (reader.ReadImageInfo(), AimIO::AimIOException);
}

// --------------------------------------------------------------------
// main: custom in order to handle argument.

int main (int argc, char** argv)
{
  ::testing::InitGoogleTest (&argc, argv);
  if (argc != 2)
  {
    std::cerr << "Need to specify location of test data\n";
    exit(-1);
  }
  test_dir = argv[1];
  return RUN_ALL_TESTS();
}
