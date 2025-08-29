#!/bin/bash
# Change permissions of the Docker socket to allow all access
chmod 666 /var/run/docker.sock
# Start Jenkins
exec /usr/local/bin/jenkins.sh