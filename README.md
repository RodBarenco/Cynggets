# Cynggets

**Cynggets** O intuito é aprender.

A ideia é fazer um esqueleto de projeto em **C++** futuramente multiplataforma, projetado para servir como base para aplicações de simulação, jogos ou sistemas complexos.

O objetivo é fornecer uma estrutura inicial organizada, modular e extensível, facilitando a integração de bibliotecas externas e boas práticas de desenvolvimento.

---

## ✨ Funcionalidades (planejadas)

* Estrutura modular para organização do código.
* Configuração cross-platform via **CMake**.

---

## 📂 Estrutura do Projeto

```bash
cynggets/
│── CMakeLists.txt         # Configuração principal do CMake
│── src/
    └── CMakeLists.txt   
    └── db.h    
    └── ecs.h   
    └── genome.h    
    └── main.cpp    
    └── nn.h    
    └── systems.h                      
└── README.md
└── QUICK_START.md

              
```

---

## ⚙️ Requisitos

* **CMake** (>= 3.16)
* **C++17** ou superior
* Compilador compatível (GCC, Clang, MSVC)

---

## 🚀 Como Compilar

Clone o repositório:

```bash
git clone https://github.com/seu-usuario/cynggets.git
cd cynggets
```

Crie a pasta de build e compile:

```bash
mkdir build && cd build
cmake ..
cmake --build .
```

---

## 🛠️ Roadmap

* [x ] Configuração inicial do CMake
* [ ] Inclusão da SFML no projeto
* [ ] Sistema de logging interno
* [ ] Exemplos de simulações simples

---

## 🤝 Contribuindo

Contribuições são bem-vindas!
Siga os passos:

1. Faça um fork do projeto
2. Crie uma branch com sua feature (`git checkout -b feature/nova-feature`)
3. Commit suas mudanças (`git commit -m 'Adiciona nova feature'`)
4. Envie para o repositório remoto (`git push origin feature/nova-feature`)
5. Abra um Pull Request

---

## 📜 Licença

Este projeto está licenciado sob a licença **MIT** – veja o arquivo [LICENSE](LICENSE) para mais detalhes.

---
