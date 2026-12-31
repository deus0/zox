# Genetics

What makes one of a kind its own: a byte a gene, from its seed, and what each changes. The feature: [genetics.md](../design/genetics.md).
Which genes there are and how far each goes is a game's data, this module knows nothing of people.

## Components
| Component | What it holds |
|---|---|
| `Genes` | a kind's list of genes, inherited by its characters. Each `Gene` has a name, what a byte of 0 and of 255 are (least, most), the part of that its kind is born with (from, to), and the float it changes: a component and where in it |
| `Genome` | genes, a byte each in their kind's order, on an entity of its own: a child of the character they're of (`genome_of`). Also a brain's packed genes ([neurals.md](neurals.md)) |
| `GenomeLink` | a brain's genome |

## How one gets its genes
1. A kind is given `Genes` where it's made (`zox_set_ptr`). `gene_narrow` keeps one to a part of its range, or to one value
2. One of the kind is spawned and its `Seed` set. `genome_born_event` (eve/) makes its genome from the seed and its kind's `Genes`, an entity under it
3. As a genome's bytes are set, by whatever, `genome_set_event` writes on its character what they change (`HeightFloat`, `BodyBuild`), a component once with all its genes in it
4. Systems read those components, never the genome

It's done as the seed is set, before a system sees the character, so no system's order matters and no frame passes. A gene's byte comes from the
seed and the gene's name (`gene_from_seed`): the same on every machine, so a room's copies come out as their host's, and a gene added or moved
leaves the others as they were. A gene renamed is a new one to everybody.

## A seed's genes, and given ones

`genome_give(world, character, bytes, length)` gives one other genes than its seed's: had from parents, chosen, or its own with one changed.

| | from its seed | given |
|---|---|---|
| which wins | | given, whichever came first. A character has one genome |
| saved, told to a room | no, its seed is and it comes back from that. It's `ShareApart` and has no `ID` | yes, its genes and about 20 bytes a change, as any member of its character ([saves.md](saves.md), [sharing.md](sharing.md)) |
| once it has a body | | the body is made again by the new genes, on every machine (src/parts/eve/genome.c) |

A genome shorter than its kind's list, from before a gene was added, has the rest from its seed. So new genes go on the list's end.

Least and most are the same for all kinds that could have young together, only from and to differ, so a byte means the same in both.

## To look at them
- `bash bsh/tool.sh view_character villager --crowd 24`: so many side by side, and each one's genes in words (`genome_text`)

## Tests
`genome_seed`, `genome_born`, `genome_given` (`src/genetics/tst`), `body_genome` (`src/parts/tst`), and `npc_copies` for a copy's ([tests.md](../engine/tests.md)).

`genes_walk` (`src/parts/tst`) holds a game's ranges to what a body can do: every gene at its least and most, walked and shoved. It reads the list of the game it runs
in, so a gene that comes to move a joint is in it with nothing added. A body that can't walk means the gene's range is too wide. A range is set as the program
starts: one changed in an open program needs it started again (`bash bsh/reload.sh --restart`).
