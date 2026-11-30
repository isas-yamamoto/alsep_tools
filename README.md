# alsep_tools

Seismic data extraction tools for the Apollo Lunar Surface Experiments
Package (ALSEP).

The tools decode the archived binary tapes of the Apollo seismic
experiments and convert them to CSV or to PostgreSQL `COPY` input:

| Data | Description | Stations |
|------|-------------|----------|
| PSE  | Passive Seismic Experiment tapes | Apollo 11, 12, 14, 15, 16 |
| WTN  | Normal-Bit-Rate Work Tapes (PSE, LSG, ...) | Apollo 12, 14, 15, 16, 17 |
| WTH  | High-Bit-Rate Work Tapes (LSPE) | Apollo 17 |

The tape formats are described in University of Texas Institute for
Geophysics Technical Report No. 118.

## Build

Requirements: a C compiler and `make`. GoogleTest (`libgtest-dev`) and
`pkg-config` are optional and only needed for the unit tests.

```sh
./configure
make
make check      # optional: run the tests
make install    # installs to /usr/local by default
```

The generated `configure` script is committed. Run `autoreconf -fi`
only if you change `configure.ac` or a `Makefile.am`.

## Tools

### CSV conversion (`csv/`)

```sh
pse2csv psefile > out.csv
wtn2csv [-i] wtnfile > out.csv
wth2csv [-i] wthfile > out.csv
```

`-i` accepts files that have a single 16-byte header instead of the
usual duplicated pair.

`pse2csv` and `wtn2csv` write one row per sample:

```
file,station,channel,frame_count,year,doy,time,value,process_flag,record_error,frame_error
```

- `station`: Apollo station number (11, 12, 14, 15, 16, 17)
- `channel`: `spz`, `lpx`, `lpy`, `lpz`, `tdx`, `tdy`, `tdz`, `ist`
  (instrument temperature); `wtn2csv` also writes the LSG channels
  `lsg`, `lsg_tide`, `lsg_free`, `lsg_temp`
- `time`: `HH:MM:SS.mmm`; sample times within a frame are spread
  evenly over the nominal frame length

`wth2csv` writes the LSPE geophone channels:

```
file,channel,year,doy,time,value
```

- `channel`: `dp1`, `dp6`, `dp11`, `dp16`, `dp_status`
- `time`: `HH:MM:SS.uuuuuu` (millisecond precision)

### Inspection (`info/`)

```sh
pseinfo [-rfd] psefile
wtninfo [-rfdi] [-p package_id] wtnfile
wthinfo [-rfdi] wthfile
```

| Option | Meaning |
|--------|---------|
| `-r` | print record (header) information |
| `-f` | print frame information |
| `-d` | print data values |
| `-i` | accept single-header files |
| `-p` | `wtninfo` only: show only this ALSEP package ID (1: Apollo 12, 2: Apollo 15, 3: Apollo 16, 4: Apollo 14, 5: Apollo 17) |

Each tool ends with a one-line CSV summary of the file.

### PostgreSQL loading (`pgcopy/`, `sql/`, `script/`)

```sh
pse2pgcopy [-y year] file_id psefile | psql DBNAME
wtn2pgcopy     file_id wtnfile | psql DBNAME
wtn2pgcopy_lsg file_id wtnfile | psql DBNAME
wth2pgcopy     file_id wthfile | psql DBNAME
```

Each tool prints a `COPY ... FROM stdin` block for one file:

| Tool | Table |
|------|-------|
| `pse2pgcopy`, `wtn2pgcopy` | `tbl_pse` |
| `wtn2pgcopy_lsg` | `tbl_lsg` |
| `wth2pgcopy` | `tbl_lspe` |

`file_id` is stored with every row to identify the source file.
`pse2pgcopy -y` overrides the year in the record header.

The SQL files are installed to `$(prefix)/share/alsep_tools`:

| File | Purpose |
|------|---------|
| `init.sql` | create `tbl_pse`, `tbl_lsg`, `tbl_lspe` (drops existing tables) |
| `create_index.sql` | add primary keys and indexes; run after loading |
| `files.sql` | `file` table mapping `file_id` to file name |
| `events.sql` | `event` table of seismic events |
| `alsep_funcs.sql` | data retrieval functions (`alsep_sp`, `alsep_lp`, `alsep_tidalxy`, `alsep_tidalzt`, `alsep_lsg`, `alsep_lspe`) |
| `uninstall_alsep_funcs.sql` | drop the functions |

`script/register_*.sh` run the `*2pgcopy` tools over the whole archive
with the `file_id` values used in `files.sql`. They expect the data
under `p11s/`, `p12s/`, ..., `wtns/` and `wths/` in the current
directory:

```sh
psql DBNAME -f init.sql
psql DBNAME -f files.sql
sh register_pse.sh | psql DBNAME
psql DBNAME -f create_index.sql
psql DBNAME -f alsep_funcs.sql
```

## Flags

`record_error` and `frame_error` (`error_flag` in the database) are bit
masks defined in `lib/error.h`:

| Bit | Name |
|-----|------|
| `0x4000` | invalid sync code |
| `0x2000` | original data has an error |
| `0x1000` | invalid date/time |
| `0x0800` | invalid frame counter |
| `0x0400` | invalid housekeeping value |
| `0x0200` | invalid format |
| `0x0010` | frame count out of sequence |
| `0x0008` | invalid Apollo station |
| `0x0004` | invalid ground station |
| `0x0002` | large frame time error (> 100 ms) |
| `0x0001` | small frame time error (10-100 ms) |

`process_flag` is defined in `lib/define.h`:

| Bit | Name |
|-----|------|
| `0x0001` | first data of the file |
| `0x0002` | top of a record |
| `0x0004` | first SPZ sample copied from the second one |

## License

See [LICENSE](LICENSE).
