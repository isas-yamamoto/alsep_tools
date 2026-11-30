/*! @file wth2csv.c
 *  @brief Convert from WTH original binary to CSV
 *  @author: Yukio Yamamoto, Ryuhei Yamada
 *  @date 2019/07/17
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <limits.h>
#include <string.h>
#include <unistd.h>
#include <inttypes.h>
#include <libgen.h>

#include "define.h"
#include "wth.h"
#include "error.h"
#include "util.h"

void usage(const char *cmd)
{
  fprintf(stderr, "usage: %s [-i] wthfile\n", cmd);
  fprintf(stderr, "  -i  ignore missing duplicated header (accept single-header files)\n");
}

void wth_csv_output(const char *filename, wth_record whr, wth_frame whf)
{
  int i;
  uint32_t doy, hh, mm, ss, ms;
  uint64_t msec_of_year;
  double dmsec = 20 * 30 / 3533.0 * 1000;

  for (i = 0; i < COUNTS_PER_FRAME_FOR_WTH_GP; ++i)
  {
    msec_of_year = whf.msec_of_year + dmsec * i / COUNTS_PER_FRAME_FOR_WTH_GP;
    msec_of_year_to_date(msec_of_year, &doy, &hh, &mm, &ss, &ms);
    printf("%s", filename);
    printf(",dp1");
    printf(",%d", whr.year);
    printf(",%d,%02d:%02d:%02d.%06d", doy, hh, mm, ss, ms * 1000);
    printf(",%d", whf.dp1[i]);
    putchar('\n');

    printf("%s", filename);
    printf(",dp6");
    printf(",%d", whr.year);
    printf(",%d,%02d:%02d:%02d.%06d", doy, hh, mm, ss, ms * 1000);
    printf(",%d", whf.dp6[i]);
    putchar('\n');

    printf("%s", filename);
    printf(",dp11");
    printf(",%d", whr.year);
    printf(",%d,%02d:%02d:%02d.%06d", doy, hh, mm, ss, ms * 1000);
    printf(",%d", whf.dp11[i]);
    putchar('\n');

    printf("%s", filename);
    printf(",dp16");
    printf(",%d", whr.year);
    printf(",%d,%02d:%02d:%02d.%06d", doy, hh, mm, ss, ms * 1000);
    printf(",%d", whf.dp16[i]);
    putchar('\n');

    printf("%s", filename);
    printf(",dp_status");
    printf(",%d", whr.year);
    printf(",%d,%02d:%02d:%02d.%06d", doy, hh, mm, ss, ms * 1000);
    printf(",%d", whf.status[i]);
    putchar('\n');
  }
}

int main(int argc, char **argv)
{

  // Generic variables
  FILE *f = NULL;
  size_t r;
  char filename[PATH_MAX + 1];
  int error_flag;
  int i;
  uint32_t doy, hh, mm, ss, ms;
  char *basec = NULL, *bname;

  // ----------------------------------------
  // Apollo related variables
  // ----------------------------------------
  unsigned char record[SIZE_HEADER];
  unsigned char header[SIZE_HEADER];
  unsigned char frame[SIZE_FRAME];
  wth_record whr;
  wth_frame *whf = NULL;
  int fsize;
  int max_wth_frame;
  int fmax = -1;
  int num_header = 2;
  int ignore_duplicated = 0;
  int ch;

  // ----------------------------------------
  // Command line option
  // ----------------------------------------
  while ((ch = getopt(argc, argv, "i")) != -1)
  {
    switch (ch)
    {
    case 'i':
      ignore_duplicated = 1;
      break;
    default:
      usage(argv[0]);
      return EXIT_FAILURE;
    }
  }
  if (argc - optind != 1)
  {
    usage(argv[0]);
    return EXIT_FAILURE;
  }
  SET_ARG(filename, optind, PATH_MAX);

  // ----------------------------------------
  // PROGRAM MAIN
  // ----------------------------------------
  f = fopen(filename, "rb");
  if (f == NULL)
  {
    log_printf(LOG_ERROR, __FILE__, __LINE__,
               "no such file: %s", filename);
    return EXIT_FAILURE;
  }

  // get filesize
  if ((fsize = filesize(filename)) < 0)
  {
    log_printf(LOG_ERROR, __FILE__, __LINE__,
               "invalid filesize: %s", filename);
    goto main_finish;
  }

  basec = strdup(filename);
  bname = basename(basec);

  // ----------------------------------------
  // Frame registration
  // ----------------------------------------
  while ((r = fread(record, sizeof(unsigned char), SIZE_HEADER, f)) > 0)
  {
    if (r != SIZE_HEADER)
    {
      log_printf(LOG_ERROR, __FILE__, __LINE__,
                 "invalid data size: %zd", r);
      goto main_finish;
    }

    whr = binary2wth_record(record);
    error_flag = check_wth_record(whr);

    if (ERROR_INVALID_FORMAT && error_flag)
    {
      log_printf(LOG_ERROR, __FILE__, __LINE__,
                 "invalid format");
      goto main_finish;
    }

    r = fread(header, sizeof(unsigned char), SIZE_HEADER, f);
    if (r != SIZE_HEADER)
    {
      log_printf(LOG_ERROR, __FILE__, __LINE__,
                 "invalid data size: %zd", r);
      goto main_finish;
    }

    // check duplicated header
    for (i = 0; i < SIZE_HEADER; ++i)
    {
      if (record[i] != header[i])
      {
        log_printf(LOG_ERROR, __FILE__, __LINE__,
                   "header is not duplicated.");
        if (!ignore_duplicated)
        {
          goto main_finish;
        }
        // single header: rewind so the bytes just read are parsed as frame data
        fseek(f, -SIZE_HEADER, SEEK_CUR);
        num_header = 1;
        break;
      }
    }

    // Allocate memory
    max_wth_frame = (fsize - SIZE_HEADER * num_header) / SIZE_FRAME;
    if ((fsize - SIZE_HEADER * num_header) % SIZE_FRAME != 0)
    {
      max_wth_frame++;
    }
    whf = (wth_frame *)malloc(max_wth_frame * sizeof(wth_frame));
    if (whf == NULL)
    {
      log_printf(LOG_ERROR, __FILE__, __LINE__,
                 "cannot allocate memory\n");
      goto main_finish;
    }

    // Read Frame
    fmax = 0;
    while ((r = fread(frame, sizeof(unsigned char), SIZE_FRAME, f)) > 0)
    {
      if (fmax >= max_wth_frame)
      {
        log_printf(LOG_ERROR, __FILE__, __LINE__,
                   "max_wth_frame is %d\n", max_wth_frame);
        goto main_finish;
      }
      whf[fmax] = binary2wth_frame(whr, frame);
      error_flag = check_wth_frame(whf[fmax], whr.year);
      wth_csv_output(bname, whr, whf[fmax]);
      fmax++;
    }
  }

main_finish:
  if (f)
  {
    fclose(f);
    f = NULL;
  }

  if (whf)
  {
    free(whf);
    whf = NULL;
  }

  if (basec)
  {
    free(basec);
    basec = NULL;
  }

  return EXIT_SUCCESS;
}
