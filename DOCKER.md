Creating an OpenPrinting CUPS Docker Image
==========================================


Prerequisites
-------------

- Install Docker with the Compose plugin.


Building and Running
--------------------

From the repository root, build the image:

   ```
   docker compose build cups
   ```

On first run, initialize the host configuration directory from the image. The
command below copies defaults when `container-config/cupsd.conf` is absent,
including when the directory contains only `logs/`. Existing files are kept:
defaults are copied only where a file does not already exist. If `cupsd.conf`
is present, the existing configuration is reused unchanged. A symlink must
point to a directory; its existing files are preserved too.

   ```sh
   set -e
   if [ -e container-config ] && [ ! -d container-config ]; then
       echo "container-config exists and is not a directory" >&2
       exit 1
   fi
   if [ -L container-config ] && [ ! -d container-config ]; then
       echo "container-config symlink must point to a directory" >&2
       exit 1
   fi
   if [ ! -f container-config/cupsd.conf ]; then
       mkdir -p container-config
       defaults_dir=$(mktemp -d)
       config_container=
       cleanup_config() {
           if [ -n "$config_container" ]; then
               docker rm -f "$config_container" >/dev/null 2>&1 || true
           fi
           rm -rf "$defaults_dir"
       }
       trap cleanup_config EXIT
       config_container=$(docker create "$(docker compose config --images)")
       docker cp "$config_container:/etc/cups/." "$defaults_dir/"
       cp -an "$defaults_dir/." container-config/
       [ -f container-config/cupsd.conf ] || { echo "Image configuration did not contain cupsd.conf" >&2; exit 1; }
       cleanup_config
       trap - EXIT
   fi
   ```

The image's baked configuration is installed during the Docker build; its
build-time scheduler setup does not add printer queues. The Compose bind mount
uses that image configuration on first run, not the host's CUPS queues. The CI
smoke test checks the expected no-queues IPP response.

Start CUPS:

   ```
   docker compose up -d --no-build
   ```

The service listens on container port 631 and publishes host port 631 by
default. Set `CUPS_PORT` to choose another host port:

   ```
   CUPS_PORT=8631 docker compose up -d --no-build
   ```

The host configuration and logs are under `container-config`. The web interface
is at `http://localhost:631/`, or at the host port selected with `CUPS_PORT`.
Use `admin` / `admin` to sign in to the image's CUPS administration interface.


Inspecting and Stopping
----------------------

View logs and open a shell in the container with:

   ```
   docker compose logs -f cups
   docker compose exec cups /bin/bash
   ```

Stop the service, or stop and remove its container and Compose network, with:

   ```
   docker compose stop
   docker compose down --remove-orphans
   ```
