# KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
# Relanza una ejecución de GitHub Actions mientras le falte máquina. GitHub cancela un trabajo que pasa 15 minutos en cola
# sin equipo libre (pasa con macOS); ese trabajo no llega a arrancar, así que lo vigila otro (rerun-without-runner.yml).
# Un fallo de verdad o una cancelación a mano no se relanzan.
# Uso: python tools/rerun_without_runner.py <id de la ejecución>   (con gh y permiso actions: write)
# Sale con 0 si ya no hay nada que relanzar y con 75 si se acaba el tiempo y aún falta máquina.
import json
import subprocess
import sys
import time

NO_RUNNER_MESSAGE = 'was not acquired by Runner'
UNSUCCESSFUL = {'failure', 'cancelled', 'timed_out', 'startup_failure'}
PAUSE_SECONDS = 10 * 60   # entre un intento sin máquina y el siguiente
POLL_SECONDS = 2 * 60
TIME_LIMIT_SECONDS = 330 * 60   # un trabajo de GitHub dura 360 minutos como máximo
STILL_WAITING = 75


def github(path):
    answer = subprocess.run(['gh', 'api', f'repos/{{owner}}/{{repo}}/{path}'], capture_output=True, text=True, encoding='utf-8', check=True)
    return json.loads(answer.stdout)


def unsuccessful_jobs(jobs):
    return [job for job in jobs if job['conclusion'] in UNSUCCESSFUL]


def lacked_runner(job):
    if job['steps']:
        return False
    annotations = github(f"check-runs/{job['id']}/annotations")
    return any(NO_RUNNER_MESSAGE in annotation['message'] for annotation in annotations)


def wait_until_completed(run_id, deadline):
    while time.monotonic() < deadline:
        if github(f'actions/runs/{run_id}')['status'] == 'completed':
            return True
        time.sleep(POLL_SECONDS)
    return False


def rerun_until_a_runner_is_free(run_id):
    deadline = time.monotonic() + TIME_LIMIT_SECONDS
    while wait_until_completed(run_id, deadline):
        pending = unsuccessful_jobs(github(f'actions/runs/{run_id}/jobs?per_page=100')['jobs'])
        if not pending:
            print('Every job succeeded: nothing to rerun.')
            return 0
        real_failures = [job['name'] for job in pending if not lacked_runner(job)]
        if real_failures:
            print('Not a lack of runners, so it is not rerun:', ', '.join(real_failures))
            return 0
        print('No runner for:', ', '.join(job['name'] for job in pending), flush=True)
        time.sleep(PAUSE_SECONDS)
        subprocess.run(['gh', 'run', 'rerun', run_id, '--failed'], check=True)
        time.sleep(POLL_SECONDS)   # la ejecución tarda unos segundos en dejar de constar como terminada
    print('Out of time, still without a runner or still building.')
    return STILL_WAITING


if __name__ == '__main__':
    sys.exit(rerun_until_a_runner_is_free(sys.argv[1]))
