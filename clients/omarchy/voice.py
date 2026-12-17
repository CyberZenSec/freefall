"""Transcribe one bounded PCM clip using Freefall's own speech providers."""

import asyncio
import os
import sys

from freefall.audio import local_speech, stt
from freefall.config import Config

RATE = 16000


async def transcribe(provider, pcm):
    if provider not in {"local", "openai"} or not (RATE // 2 <= len(pcm) <= RATE * 60):
        return 2
    config = Config()
    spec = local_speech.DEFAULT if provider == "local" else config.stt
    if provider == "openai":
        # The record button explicitly discloses OpenAI. Do not redirect
        # recordings to an environment-configured third-party endpoint.
        if spec != "openai:gpt-4o-mini-transcribe":
            return 3
        os.environ.pop("FREEFALL_OPENAI_BASE_URL", None)
    elif local_speech.problem(spec):
        return 4
    recognizer = stt.make_stt(spec, config)
    if stt.missing_key(recognizer):
        return 5
    text = await recognizer.transcribe(pcm, RATE)
    print(" ".join(text.split()))
    return 0


if __name__ == "__main__":
    raise SystemExit(asyncio.run(transcribe(sys.argv[1], sys.stdin.buffer.read(RATE * 60 + 1))))
