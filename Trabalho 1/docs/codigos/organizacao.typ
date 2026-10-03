#figure(
  ```bash
├── source
│   ├── api/
│   │   ├── app.py
│   │   ├── requirements.txt
│   │   └── templates
│   │       └── server.html
│   └── backend/
│       ├── client.c
│       ├── server.c
│       └── utils/
│           ├── ack.h
│           ├── crc32.h
│           ├── retransmission.h
│           ├── utils.h
│           └── worker_pool.h
└── tests/
    ├── duplicate_filename.py
    ├── Makefile
    ├── resume_transfer.py
    ├── simple_transfer.py
    ├── stress.py
    └── utils.py

  ```,
  kind: "code",
  supplement: "Código",
  caption: [Estrutura do Projeto Simplificada],
) <organizacao>