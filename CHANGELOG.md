# Changelog

### 1.3.0
  * VerusHash 2.3: block headers with solution version 9 or higher, which Verus v1.3 uses from
    December 4, 2026 19:00 UTC, are hashed with VerusHash 2.3. Without it every share and block
    mined on the new version is rejected. `hash2b3` is new
  * The VerusHash sources are now those of VerusCoin/verushash-node with VerusHash 2.3, which match
    the Verus daemon v1.3.0 (see native/verushash/README.md)

### 1.2.1
  * Updated jobs at the same block height are sent as clean jobs. They carry new merge mining data, and
    ccminer kept hashing the old job until the next block, so merge-mined blocks it found were dropped by
    the daemon
  * The status log line shows how many chains are merge mined, at which difficulty, and how many
    merge-mined blocks were submitted

### 1.2.0
  * Merge mining of PBaaS chains is reported: the `status` and `json` commands show how many chains the current
    work includes and the difficulty a share has to reach to count for the easiest of them

### 1.1.0
  * New `payoutAddress` option: the daemon is asked to pay block rewards to this R-address, and block templates
    that pay anywhere else are not handed out. `mineraddress` in `VRSC.conf` is no longer needed
  * New `json` command with the state of the server, daemon, miners and blocks as one JSON object
  * New `blocksFile` option for where found blocks are recorded

### 1.0.0 - Verus solo stratum server
  * Reduced s-nomp to a single process, command line only solo mining stratum server for VerusCoin
  * Removed the website, API, payment processing, redis, MPOS mode, profit switching, clustering and all other coins
  * Added an interactive console and `scripts/cli.js` commands: miners, hashrate, status, blocks, loglevel, stop
  * Hashing module rebuilt from the portable VerusHash code so it compiles on ARM, no libsodium or boost needed
  * No npm dependencies left, node-stratum-pool is included as `lib/stratum` (bignum replaced by BigInt)
  * The server waits for the daemon instead of giving up when it is not reachable

### 20161127
  * Fixed payment processor crashes
  * Fixed varDiff and set default to 0.125
  * Fixed merkleRoot issue with multiple transactions in each block
  * Fixed incorrect hashrates
  * Begin compatibility testing with Node 7+
  * Added t_address -> z_address -> t_address coin transfer function
  

