FROM ubuntu:22.04

ENV DEBIAN_FRONTEND=noninteractive

# Install MPICH, SSH, and build tools
RUN apt-get update && apt-get install -y \
    mpich \
    libmpich-dev \
    openssh-server \
    openssh-client \
    build-essential \
    vim \
    && rm -rf /var/lib/apt/lists/*

# Create mpiuser
RUN useradd -m -s /bin/bash mpiuser && \
    echo "mpiuser:mpiuser" | chpasswd

# Setup SSH for passwordless access
RUN mkdir -p /home/mpiuser/.ssh && \
    ssh-keygen -t rsa -b 2048 -f /home/mpiuser/.ssh/id_rsa -N "" && \
    cp /home/mpiuser/.ssh/id_rsa.pub /home/mpiuser/.ssh/authorized_keys && \
    chmod 700 /home/mpiuser/.ssh && \
    chmod 600 /home/mpiuser/.ssh/authorized_keys && \
    chown -R mpiuser:mpiuser /home/mpiuser/.ssh

# SSH server configuration
RUN mkdir /var/run/sshd && \
    echo "StrictHostKeyChecking no" >> /etc/ssh/ssh_config && \
    echo "PasswordAuthentication yes" >> /etc/ssh/sshd_config && \
    echo "PermitRootLogin yes" >> /etc/ssh/sshd_config

# Create shared working directory
RUN mkdir -p /home/mpiuser/mpi_work && \
    chown -R mpiuser:mpiuser /home/mpiuser/mpi_work

# Copy source code
COPY p13_005.c /home/mpiuser/mpi_work/p13_005.c

# Compile MPI program
RUN cd /home/mpiuser/mpi_work && \
    mpicc -O2 -o p13_005 p13_005.c -lm && \
    chown mpiuser:mpiuser p13_005

# Expose SSH port
EXPOSE 22

# Start SSH daemon
CMD ["/usr/sbin/sshd", "-D"]
