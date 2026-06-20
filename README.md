# MPI Matrix Multiplication - Multi-Node dengan Docker

## Deskripsi
Program perkalian matriks paralel menggunakan MPICH, dijalankan pada multi-node via Docker.

## Struktur File
```
.
├── p13_005.c           # Source code MPI (bahasa C)
├── Dockerfile          # Image Docker untuk node MPI
├── docker-compose.yml  # Konfigurasi multi-node (1 master + 5 worker)
└── README.md           # Panduan ini
```

## Cara Menjalankan

### 1. Build & Start Container
```bash
docker-compose up -d --build
```

### 2. Setup SSH Passwordless antar Container
```bash
# Masuk ke master
docker exec -it mpi-master bash

# Sebagai mpiuser, copy SSH key ke semua worker
su - mpiuser
ssh-copy-id mpiuser@mpi-worker1
ssh-copy-id mpiuser@mpi-worker2
ssh-copy-id mpiuser@mpi-worker3
ssh-copy-id mpiuser@mpi-worker4
ssh-copy-id mpiuser@mpi-worker5
```

### 3. Jalankan Eksperimen Manual

#### 3 Node (1 master + 2 worker)
```bash
# Buat hostfile
cat > /tmp/hostfile3 << EOF
mpi-master:2
mpi-worker1:1
EOF

# Jalankan
mpirun --hostfile /tmp/hostfile3 -np 3 /home/mpiuser/mpi_work/p13_005 500
```

#### 4 Node
```bash
cat > /tmp/hostfile4 << EOF
mpi-master:2
mpi-worker1:1
mpi-worker2:1
EOF
mpirun --hostfile /tmp/hostfile4 -np 4 /home/mpiuser/mpi_work/p13_005 500
```

#### 5 Node
```bash
cat > /tmp/hostfile5 << EOF
mpi-master:2
mpi-worker1:1
mpi-worker2:1
mpi-worker3:1
EOF
mpirun --hostfile /tmp/hostfile5 -np 5 /home/mpiuser/mpi_work/p13_005 500
```

#### 6 Node
```bash
cat > /tmp/hostfile6 << EOF
mpi-master:2
mpi-worker1:1
mpi-worker2:1
mpi-worker3:1
mpi-worker4:1
EOF
mpirun --hostfile /tmp/hostfile6 -np 6 /home/mpiuser/mpi_work/p13_005 1000
```

### 4. Contoh Ukuran Matriks yang Bisa Diuji
- Ratusan: 100×100, 200×200, 300×300, 500×500, 700×700
- Ribuan  : 1000×1000, 1500×1500, 2000×2000

Untuk mengganti ukuran matriks, ubah argumen terakhir pada perintah `mpirun`.
Contoh:

```bash
mpirun --hostfile /tmp/hostfile4 -np 4 /home/mpiuser/mpi_work/p13_005 1000
```

## Cara Kerja Algoritma

1. **Root (rank 0)** membangkitkan matriks A dan B secara acak
2. **Broadcast** matriks B ke semua proses
3. **Scatter** baris-baris matriks A ke setiap proses (menggunakan `MPI_Scatterv` untuk distribusi merata)
4. Setiap proses **menghitung perkalian lokal**: baris lokalnya × seluruh B
5. **Gather** hasil ke root menggunakan `MPI_Gatherv`
6. Root mencetak waktu eksekusi dan (opsional) memverifikasi hasil

Program juga menampilkan pembagian kerja setiap rank, misalnya:

```text
[Rank Work Distribution]
  Rank 0 on mpi-master   -> computes C rows 0 to 166 (167 rows)
  Rank 1 on mpi-master   -> computes C rows 167 to 333 (167 rows)
  Rank 2 on mpi-worker1  -> computes C rows 334 to 499 (166 rows)
```

## Stop Container
```bash
docker-compose down
```
