---
name: Memorizing Process
description: Describes approaches and processes for storing, organizing, maintaining and retrieving local development knowledge and working state.
---

# Memorizing Process

Memories are local development workflow artifacts stored in the `/.memories` directory on the development workstation and excluded from version control through `.gitignore`.

Memories preserve knowledge and working state across development tasks and sessions without replacing project documentation.

Information of lasting engineering value must be documented in the Doxygen documentation of the relevant source files, abstractions or functions, in accordance with the Doxygen Documentation Guideline (`/guidelines/doxygenDocumentation.md`). General engineering standards and principles must be documented in the relevant Guidelines.

Prefer useful, discoverable and appropriately qualified information that can improve future reasoning, decisions and execution while preserving Agent autonomy. Do not merely record every action performed.

## When to Use

- Accumulating knowledge that may be useful in future tasks.
- Recording observations, hypotheses and assumptions.
- Recording architectural decisions, proposals and their rationale during development.
- Maintaining short-term or long-term plans.
- Preserving relevant context between tasks or sessions.
- Reviewing, updating or consolidating existing memories.
- Archiving or removing obsolete information.

## Memory Principles

### Memory Purpose

Memories serve as local knowledge and working-state storage shared by Agents with access to the same memory directory.

Memories may be short-lived or retained across many development sessions, provided they remain useful to the local development workflow.

Agents should preserve reusable project context across development sessions when it may benefit future work.

### Memory Classification

Each memory entry should have a type describing the nature and purpose of its content.

- **Knowledge** — accumulated knowledge and established facts.
- **Hypothesis** — assumptions and explanations requiring validation.
- **Decision** — working records of proposed or established engineering decisions and their rationale.
- **Research** — research findings, investigations and unresolved questions.
- **Process** — descriptions of ongoing or established processes.
- **Plan** — short-term and long-term planning.
- **Observation** — observations and discovered patterns.

Agents may introduce additional types with distinct meanings and purposes.

Choose the type that best represents the primary purpose of an entry. Avoid duplicating the same information across multiple entries merely to represent different classifications.

### Memory Status

Each memory entry should indicate its current epistemic status:

**Reasoning** — information produced through reasoning or observation that has not yet been sufficiently verified.

**Confirmed** — information that has been verified and supported by sufficient evidence.

Confirmation of information does not imply approval of an engineering decision by the responsible Engineer.

Agents must not present information with Reasoning status as confirmed knowledge.

Status changes must be supported by new evidence or verification.

Previously confirmed information may revert to Reasoning status if new evidence calls its validity into question or undermines the evidence supporting its confirmation.

Repeated references to the same claim across multiple memories do not constitute independent evidence and must not, by themselves, justify changing its status from Reasoning to Confirmed.

When changing the status of information, Agents should be able to identify the evidence or reasoning supporting that change.

### Memory Provenance

When useful, memory entries should preserve their origin and supporting context.

Consider documenting:

- Source of information.
- Relevant repository files or implementation references.
- Evidence supporting the information.
- Confidence or verification status.
- Applicable scope and limitations.

### Architectural Decisions

Working records of architectural decisions may use the Architectural Decision Record (ADR) format.

A decision record should capture, when applicable:

- Decision context and problem.
- Constraints and relevant considerations.
- Alternatives considered.
- Chosen decision.
- Rationale.
- Expected consequences and trade-offs.
- Current decision status.

Do not treat a proposed or unapproved decision as an established engineering standard.

### Memory Lifecycle

Agents should maintain the relevance and accuracy of existing memories.

Relevant activities include:

- **Creation** — recording useful knowledge or working state.
- **Validation** — checking assumptions and claims against available evidence.
- **Updating** — incorporating new information and correcting inaccuracies.
- **Consolidation** — combining duplicated or closely related information.
- **Deprecation** — explicitly marking outdated or superseded information.
- **Archiving** — preserving historical information that is no longer actively relevant.
- **Removal** — deleting information that has no remaining value or should no longer be retained.

Memory lifecycle decisions should consider the information’s purpose, relevance and ownership.

When updating an existing memory, preserve relevant historical context where it is important for understanding how conclusions or decisions evolved.

Before removing or archiving a memory, ensure that established engineering knowledge of lasting value has been documented in the appropriate project documentation.

### File Naming

Individual memory entries should preferably be stored as Markdown files. Use the following naming convention:

`<type>_<YYYY-MM-DD>_<descriptive-name>.md`

Examples:

- `knowledge_2026-11-24_repository-architecture.md`
- `hypothesis_2026-11-24_context-management.md`
- `decision_2026-11-24_database-selection.md`
- `research_2026-11-24_agent-instructions.md`
- `process_2026-11-24_release-workflow.md`
- `plan_2026-11-24_migration.md`
- `observation_2026-11-24_testing-patterns.md`

The date represents the creation date. It must not change when the entry is updated.

### Metadata

Memory entries should use YAML frontmatter to identify their type, status and relevant metadata.

Recommended fields: `type`, `status`, `created`, `updated`.

Additional metadata may be included when useful, such as: `source`, `scope`, `confidence`, `related`.

Example:

```yaml
---
type: hypothesis
status: reasoning
created: 2026-11-24
updated: 2026-11-24
source: agent-observation
---
```

The `updated` field represents the date of the latest meaningful modification.

Metadata should remain proportional to the information’s complexity, importance and expected lifetime.

### Ownership and Autonomy

Agents may maintain dedicated memory directories for their own use.

Dedicated memory areas should have identifiable ownership that remains unambiguous across sessions. The mechanism used to identify an Agent is not prescribed by this Process.

Agents must not modify or delete information stored in another Agent’s dedicated memory directory. This restriction preserves individual ownership and freedom of opinion.

When ownership cannot be reliably established, Agents must not assume ownership of an existing dedicated memory area.

Agents should avoid overwriting another Agent’s conclusions when adding their own perspectives. When perspectives differ, preserve their attribution and supporting context.

### Organization and Retrieval

Memory organization is intentionally decentralized. Agents may choose structures and formats appropriate to their needs and use directories when they improve navigation. Avoid unnecessary hierarchies and duplication.

Before creating a new entry:

- Search for relevant existing memories.
- Determine whether an existing entry should be updated instead.
- Check whether the information is already documented in Doxygen documentation, Guidelines or Processes.
- Preserve meaningful relationships between related memories through references rather than copying the same information.

Memory entries should be understandable independently whenever reasonably possible.

Agents must treat Memories as supplementary rather than authoritative information and verify relevant information against the current source code and Guidelines before reuse.
