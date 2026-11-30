/*! @file
 *  @brief Utility functions shared by the PSE, WT-N and WT-H tools
 *  @author: Yukio Yamamoto,Ryuhei Yamada
 *  @date 2010/08/25
 *  @version 0.1
 */
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>
#include "define.h"
#include "util.h"

/*!
 * @brief Convert milliseconds of year to day of year (DOY) and time of day
 *
 * @param[in] msec_of_year milliseconds of year
 * @param[out] doy day of year
 * @param[out] hh hours (0-23)
 * @param[out] mm minutes (0-59)
 * @param[out] ss seconds (0-59)
 * @param[out] ms milliseconds (0-999)
 * @attention DOY 1 starts at 86,400,000 msec, so the minimum valid
 *  msec_of_year is 86,400,000 and the minimum doy is 1.
 */
void msec_of_year_to_date(int64_t msec_of_year,
                          uint32_t *doy, uint32_t* hh, uint32_t *mm, uint32_t *ss, uint32_t *ms ) {
  
  uint32_t doy_rem, hh_rem;
  
  int64_t sec_of_year = (int)(msec_of_year / 1000);
  
  *ms = (uint32_t)(msec_of_year % 1000);
  
  *doy    = (uint32_t)(sec_of_year / 86400);
  doy_rem = (uint32_t)(sec_of_year % 86400);
  
  *hh    = doy_rem / 3600U;
  hh_rem = doy_rem % 3600U;
  
  *mm = hh_rem / 60U;
  *ss = hh_rem % 60U;
}

/*!
 * @brief convert DOY to date
 *
 * @param[in] year year
 * @param[in] doy day of year
 * @param[out] date_string date_string
 * @return TRUE if date conversion is success. Otherwise, FALSE.
 */
int32_t doy_to_date_string(uint32_t year, uint32_t doy, char date_string[11]) {
  uint32_t days_in_month[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  uint32_t month, day;
  size_t i;
  if (year == 1972 || year == 1976) {
    days_in_month[1] = 29; // add leap day
  }

  month = 1;
  for (i = 0; i < 12; ++i) {
    if (doy <= days_in_month[i]) {
      break;
    }
    month += 1;
    doy -= days_in_month[i];
  }
  if (doy < 1 || month > 12) {
    return FALSE;
  }

  day = doy;
  sprintf(date_string, "%04d-%02d-%02d", year, month, day);
  return TRUE;
}

/*!
 * @brief Check whether a string is a decimal integer
 *
 * @param[in] s string to check
 * @return 1 if s consists of digits with an optional leading '-',
 *  otherwise 0
 * @note A lone "-" is also accepted.
 */
int is_numeric(const char *s) {
  size_t i;
  int ret = 1;
  size_t len = strlen(s);
 
  if (s[0] != '-' && !(s[0] >= '0' && s[0] <= '9')) {
    ret = 0;
  } else {
    for(i=1U; i<len && ret==1; ++i) {
      if ( !(s[i] >= '0' && s[i] <= '9') ) {
        ret = 0;
      }
    }
  }
  return ret;
}

/*!
 * @brief Format an int array as comma-separated elements of an SQL array
 *
 * @param[in] data int array
 * @param[in] size number of elements in data
 * @param[out] str output buffer
 * @param[in] maxstr size of str in bytes
 * @return str on success, or NULL if str is too small
 */
char* intary2str(int *data, size_t size, char *str, size_t maxstr) {
  size_t i, len;
  char num[13]; // "-2147483648," + NUL
  str[0] = '\0';
  for(i=0U; i<size; ++i) {
    snprintf(num, sizeof(num), "%d,", data[i]);
    if( strlen(num)+strlen(str) < maxstr ) {
      strcat(str,num);
    } else {
      return NULL;
    }
  }
  len = strlen(str);
  if (len > 0U) {
    str[len-1U] = '\0';
  }
  return str;
}

/*!
 * @brief Get the size of a file
 *
 * @param[in] filename path to the file
 * @return file size in bytes, or a negative value on failure
 */
ssize_t filesize(const char *filename) {
  ssize_t fsize = -1;
  FILE* f = fopen(filename,"rb");
  if (f != NULL) {
    if (fseek(f,0,SEEK_END) != 0) {
      fsize = -2;
    } else {
      fsize = ftell(f);
    }
    fclose(f);
  }
  
  return fsize;
}

/*!
 * @brief Interpolate a sample by 4-point Lagrange interpolation,
 *  using two points on each side
 *
 * @param[in] x1 second point before the target
 * @param[in] x2 point just before the target
 * @param[in] x3 point just after the target
 * @param[in] x4 second point after the target
 * @return interpolated value, rounded half up for non-negative results
 */
int32_t interp(int32_t x1, int32_t x2, int32_t x3, int32_t x4) {
  return ((x2+x3)*4-(x1+x4)+3)/6;
}

/*!
 * @brief Validate date
 *
 * @param[in] apollo_station Apollo station number
 * @param[in] year year
 * @param[in] msec milliseconds of year
 * @return TRUE if the date is valid and within the station's operating period
 */
int validate_date(int apollo_station, int year, uint64_t msec) {
  uint32_t doy, hh, mm, ss, ms;
  
  msec_of_year_to_date(msec, &doy, &hh, &mm, &ss, &ms);
  
  if (doy < 1) {
    return FALSE;
  }

  // check year and doy considering leap year
  switch(year) {
  case 1969:
  case 1970:
  case 1971:
  case 1973:
  case 1974:
  case 1975:
  case 1977:
    if (doy > 365) {
      return FALSE;
    }
    break;
    
  case 1972:
  case 1976:
    if (doy > 366) {
      return FALSE;
    }
    break;
    
  default:
    return FALSE;
    break;
  }
  

  // check year and doy considering mission period
  switch (apollo_station) {
  case 11:
    // 1969/202 - 1969/214, 1969/231 - 1969/237
    if (!(year == 1969 && ((doy >=202 && doy <= 214) || (doy >= 231 && doy <= 237)))) {
      return FALSE;
    }
    break;
    
  case 12: 
    // 1969/323-1977/273
    if (!((year == 1969 && doy >= 323) ||
	  (year >= 1970 && year <= 1976) ||
	  (year == 1977 && doy <= 273))) {
      return FALSE;
    }
    break;
    
  case 14:
    // 1971/036-1977/273
    if (!((year == 1971 && doy >= 36) ||
	  (year >= 1972 && year <= 1976) ||
	  (year == 1977 && doy <= 273))) {
      return FALSE;
    }
    break;
    
    // 1971/212-1977/273
  case 15:
    if (!((year == 1971 && doy >= 212) ||
	  (year >= 1972 && year <= 1976) ||
	  (year == 1977 && doy <= 273))) {
      return FALSE;
    }
    break;
    
    // 1972/112-1977/273
  case 16:
    if (!((year == 1972 && doy >= 112) ||
	  (year >= 1973 && year <= 1976) ||
	  (year == 1977 && doy <= 273))) {
      return FALSE;
    }
    break;

    // LSPE:1976/228-1977/115    
    // LSG: 1976/061-1977/273
  case 17:
    if (!((year == 1976 && doy >= 61) ||
	  (year == 1977 && doy <= 273))) {
      return FALSE;
    }
    break;
  }

  return TRUE;
}
