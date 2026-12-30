import re
from hashlib import blake2b
from random import Random
from secrets import randbits
from pydantic import BaseModel, ConfigDict, Field


class Exploration(BaseModel):
    model_config = ConfigDict(
        strict=True, frozen=True, extra="forbid", allow_inf_nan=False
    )
    seed: int | None = Field(default=None, ge=0, le=2**53 - 1)
    budget: int | None = Field(default=None, ge=1, le=64)
    rate: float = Field(default=0.0, ge=0, le=1)
    audit: bool = False


_FAMILIES = {
    "stage-signed-load": "signed-load",
    "promote-signed-test": "signed-load",
    "widen-byte-temporary": "byte-lifetime",
    "split-byte-constant": "byte-lifetime",
    "rebase-next-store-group": "store-address",
    "direct-first-store": "store-address",
    "direct-symbol-store-group": "store-address",
    "stage-field-address": "field-base",
    "share-field-base": "field-base",
    "initialize-publish-base": "field-base",
}


def transformation_family(name: str) -> str:
    key = re.sub(r"[-_]\d+$", "", name) or name
    return _FAMILIES.get(key, key)


def choose(plans, policy):
    leader = transformation_family(plans[0]["name"])
    rate = policy.rate
    selected, receipt = select(plans, policy.seed, policy.budget, rate)
    receipt.update(leader_family=leader)
    if policy.audit and receipt["deferred"]:
        index = Random(receipt["seed"] ^ 0xA11D).randrange(len(receipt["deferred"]))
        name = receipt["deferred"].pop(index)
        receipt["audit"] = name
        selected.append(next(p for p in plans if p["name"] == name))
    return selected, receipt


def add_options(parser):
    parser.add_argument("--seed", type=int, help="replay a recorded exploration seed")
    parser.add_argument(
        "--budget", type=int, help="maximum eligible proposals per selector, 1..64"
    )
    parser.add_argument(
        "--explore-rate",
        type=float,
        default=0.0,
        help="probability of drawing a non-leading eligible proposal per slot",
    )


def options(args):
    return Exploration(
        seed=args.seed,
        budget=args.budget,
        rate=args.explore_rate,
        audit=getattr(args, "audit", False),
    )


def batch_policies(args, refs):
    policy = options(args)
    every = args.audit_every
    if every is None:
        if args.audit_offset is not None:
            raise ValueError("--audit-offset requires --audit-every")
    elif policy.audit or every < 1:
        raise ValueError("--audit-every must be positive and cannot accompany --audit")
    offset = args.audit_offset or 0
    if offset < 0:
        raise ValueError("--audit-offset must be nonnegative")
    policies = []
    for position, ref in enumerate(refs, start=offset + 1):
        seed = policy.seed
        if seed is not None:
            seed = int.from_bytes(
                blake2b(f"{seed}:{ref}".encode(), digest_size=6).digest(), "big"
            )
        audit = policy.audit or (every is not None and position % every == 0)
        policies.append(policy.model_copy(update=dict(seed=seed, audit=audit)))
    return policies


def select(plans, seed=None, budget=None, rate=0.0):
    policy = Exploration(seed=seed, budget=budget, rate=rate)
    seed = policy.seed if policy.seed is not None else randbits(53)
    rng = Random(seed)
    remaining = list(plans)
    order = [p["name"] for p in remaining]
    if len(set(order)) != len(order):
        raise ValueError("duplicate exploration candidate")
    chosen = []
    explored = []
    slots = min(len(order), policy.budget or len(order))
    for slot in range(slots):
        index = 0
        protect_leader = slot == 0 and slots >= 2
        if not protect_leader and len(remaining) > 1 and rng.random() < policy.rate:
            index = rng.randrange(1, len(remaining))
            explored.append(remaining[index]["name"])
        chosen.append(remaining.pop(index))
    return chosen, dict(
        seed=seed,
        protected_leader=slots >= 2,
        budget=budget,
        rate=rate,
        eligible=order,
        selected=[p["name"] for p in chosen],
        explored=explored,
        deferred=[p["name"] for p in remaining],
    )
