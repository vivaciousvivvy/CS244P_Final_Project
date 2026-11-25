# Cabinet Guard
## Keshav Mehta, Vivek Srirama, and Richard Zou

## Docker services

The Docker Compose stack reads InfluxDB initialization settings from a local
`.env` file, which is not tracked by Git. From `src/cabinetguard-stack`, copy
`.env.example` to `.env` and replace the example password and token with
unique values. Then start the services:

```sh
cd src/cabinetguard-stack
cp .env.example .env
# Edit .env with your own settings before starting the services.
docker compose up -d
```

Compose substitutes these values into the InfluxDB container environment.
Keep `.env` private and do not commit it. The example file contains placeholders
only; it is safe to commit.