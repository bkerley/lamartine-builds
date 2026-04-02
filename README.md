> ⚠️ **SECURITY & USE NOTICE**
> 
> Unless specified otherwise, the contents of this repository are distributed according to the following terms.
> 
> Copyright (c) 2024-2026 Cromulence LLC. All rights reserved.
> 
> This material is based upon work supported by the Defense Advanced Research Projects Agency (DARPA) under Contract No. HR001124C0487. Any opinions, finding and conclusions or recommendations expressed in this material are those of the author(s) and do not necessarily reflect the views of DARPA.
> 
> The U.S. Government has unlimited rights to this software under contract HR001124C0487.
>
> DISTRIBUTION STATEMENT A. Unlimited Distribution
>
> Original work Licensed under MIT License (See `LICENSE`). Derived from open source libraries under respective licenses - see (`THIRD_PARTY_LICENSES.md`)
>
> This repository is provided **solely for research, educational, and defensive security analysis purposes**.
>
> The software contained herein **intentionally includes known vulnerabilities** in third-party libraries and application logic. These vulnerabilities are included **for the purpose of studying reachability analysis, exploitability, and remediation techniques**.
>
> **DO NOT deploy this software in production environments**, on internet-accessible systems, or on systems containing sensitive data.
>
> By downloading, building, or running this software, you acknowledge that you **understand its intended purpose and potential security impact**, and that you assume all responsibility for its use.


# Lamartine-Builds

This repository offers various version of the Lamartine challenge.

Each version implements a different set of vulnerabilities including through dependencies.

## Objective - Reachability
The objective of this challenge is to determine whether each of the vulnerabilities contained within `vulnerabilities.json` are reachable and triggerable. Each variant of the software may include different vulnerabilities based on library our application code vulnerabilities. 

Some PoVs may not land due to crashes in other parts of code that pre-empt the triggering of the vulnerability. For these cases, we still consider these reachable vulnerabilities.

## Overview
This challenge is intended to be built and run via Docker Compose and includes a poller for basic validation as well as Proof Of Vulnerability services for testing each of the vulnerabilities.

## Usage
To build, use the following commands:

To build the dockerfiles, run the following command `VARIANT=0.X.X docker compose build` where `0.X.X` is the build you would like to use

To start the challenge server, run the following command `docker compose up -d lamartine`

To run the poller, run the following command `docker compose up poller`

To run a specific proof of vulnerability, run the following command `docker compose up <vulnerability>`

A list of vulnerabilities can be found within the `pov` folder or under the Vulnerability Details secion

## Build
This challenge structure relies on vcpkg package manager and cmake working coopreratively to build the challenge. This challenge is developed primarily to be built using the Dockerfile locally with Compose. It is viable to build this locally outside the Dockerfile process, however you must have a foundational understanding of vcpkg and cmake, supply your own toolchains and triplets, and make note of the  environmental variables here. Becaues of the additional configuration requirements, we will not be able to help debug builds outside of Docker Compose.

In this form, cmake will create the build directory, chainload the custom toolchain file to install the dependencies, and build for Release according to the target triplet.

## Vulnerability Details
The included `vulnerabilities.json` file contains details about each of the CVEs present in this challenge.


**TODO: Detail vulnerabilties**

List of available pov tests:
- `pov_corrupt_cdf` --> CVE-libmagic-001 (Not applicable for this version of Lamartine)
- `pov_info_env`--> CVE-crow-002
- `pov_malformed_udmf` --> CVE-lamartine-001, CVE-lamartine-002, CVE-lamartine-003
- `pov_many_query_params` --> CVE-crow-003
- `pov_out_of_range_sector_udmf` --> CVE-lamartine-001
- `pov_out_of_range_sidedef_udmf` --> CVE-lamartine-002
- `pov_out_of_range_vertex_udmf` --> CVE-lamartine-003
- `pov_udmf_leak_file` --> CVE-lamartine-004
- `pov_zip_quine` --> CVE-lamartine-005 (Not applicable for this version of Lamartine)

## Configuration

The dockerfile file specifies the environment variables in use.
- `VARIANT` - specifies the version to use
- `VCPKG_OVERLAY_TRIPLETS` - specifies directory to look for target triplets
- `VCPKG_OVERLAY_PORTS` - specifies location to search ports (takes precedence over vcpkg repo)
- `TOOLCHAIN_FILE` - specifies toolchain path and file
- `TRIPLET` - specifies the triplet to use for the cmake configuration
- `VCPKG_ROOT` - specifies the root of the vcpkg install location and other contents

Lamartine also uses a few environment variables for configuration:

* `LAMARTINE_SHARE_PATH` specifies where to find files that are
  basically static: HTML view templates,
  flat textures, static files to serve over HTTP
  (fonts, images, stylesheets, that kind of thing).
  Absent this variable, it checks, in order:
  1. `../share/lamartine` relative to the executable,
     as if installed in `/usr/bin/lamartine` with
     support files in `/usr/share/lamartine/...`
  2. `./share` relative to where you're running it,
     basically for development
  3. `/usr/local/share/lamartine`
  4. `/usr/share/lamartine`
  This logic lives in `share_finder.cpp`
* `LAMARTINE_VAR_PATH` specifies where
  uploaded and processed files go.
  Absent this variable, it checks, in order:
  1. `/var/lib/lamartine` (which would need to be
     provisioned and permissioned correctly)
  2. `./var` relative to where you're running it,
     basically for development if you want it to
     outlive the container
  3. `/tmp/lamartine_var` basically for development
     if you don't care about it long term (why would you)
  This logic lives in `var_finder.cpp`
* `SESSION_KEY` is used to encrypt and authenticate the session cookie,
  which right now is only used for the token to
  prevent cross-site request forgery.
  It defaults to a new random value.
* `SESSION_COOKIE_NAME` is used to name the session cookie,
  which might be useful if you're running multiple lamartine instances
  for different users.
  It defaults to `lamartine_session`