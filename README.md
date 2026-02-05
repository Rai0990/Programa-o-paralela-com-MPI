# Simulação de Propagação Viral (HPC com MPI)

Este projeto implementa e compara duas abordagens para a simulação de propagação de vírus baseada em Autômatos Celulares: uma versão **Sequencial (CPU)** e uma versão **Paralela Distribuída (MPI)**.

O objetivo é demonstrar técnicas de Computação de Alto Desempenho, decomposição de domínio e comunicação entre processos para atingir eficiência em simulações complexas.

## 🛠️ Pré-requisitos

O projeto foi desenvolvido em ambiente Linux. Para compilar e executar, você precisará dos compiladores padrão e da biblioteca MPI.

### Instalação (Ubuntu / Debian)
Execute o comando abaixo para instalar as ferramentas necessárias:

```bash
sudo apt update
sudo apt install build-essential openmpi-bin libopenmpi-dev
