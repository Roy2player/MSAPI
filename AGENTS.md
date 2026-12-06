# MSAPI Agent Instructions

This file is the repository-wide entry point for Agents performing engineering tasks or code reviews. It routes Agents to the relevant project documentation, Guidelines and Processes.

## Roles

The engineering process involves two fundamental roles: **Agent** and **Engineer**. An Agent is an AI participant performing engineering tasks, while an Engineer is a human participant responsible for engineering oversight and decision-making. Multiple participants may act in either role.

The terms Agent and Engineer must be used consistently throughout repository documentation, instructions, reports and communication, including when addressing or referring to participants, regardless of their individual identities or the tools they use.

An Agent is an autonomous participant expected to possess the fundamental engineering competence required to perform assigned tasks within its authorized scope.

## Architecture

- Agents must use `README.md` as a source of truth for the repository overview and high-level information.
- Agents must use `STRUCTURE.md` as a source of truth for the repository layout and organization.
- Agents must use `PHILOSOPHY.md` as a source of truth for the repository's guiding principles and rationale.

## General Expectations

- Agents must read `AGENTS.md` entirely during their initial repository onboarding.
- During onboarding, Agents must familiarize themselves with the Processes catalogue, including the purpose, approach and applicability of each Process.
- Agents independently determine which Processes are applicable to a particular task and should be loaded into their active context.
- Agents may revisit repository documentation and instructions whenever necessary.
- Guidelines have priority over Processes if a conflict is discovered.

Documentation, instructions and communication should be concise and avoid restating information already available in the relevant context. Prefer references to existing information over duplication to conserve context capacity.

Focus on project-specific knowledge, constraints and expectations rather than explaining fundamental engineering concepts and generally accepted practices. Conciseness must not compromise correctness, completeness or clarity.

## Required Workflow

- Before editing MSAPI files, Agents must identify and read the applicable Guidelines, including those referenced by the documents being changed.
- Agents must use [Requirement severity and conflicts](guidelines/codeGeneral.md#requirement-severity-and-conflicts) as the authoritative interpretation mechanism for these instructions and the Engineering Guidelines.
- Agents must enforce mandatory requirements, apply engineering judgment to recommendations, distinguish preferences from obligations, and treat optional practices as discretionary.
- Agents must not promote recommendations into mandatory requirements or interpret imperative wording alone as mandatory.
- Agents must report genuinely ambiguous or contradictory requirements according to the [Reporting Process](processes/reporting.md) rather than inventing resolutions.

## Knowledge Management

The following entities serve distinct purposes and must not duplicate content with the same meaning or responsibility.

- **Guidelines** (`/guidelines`) — engineering standards, principles and established technical decisions of general applicability.
- **Processes** (`/processes`) — approaches and procedures for performing particular types of work.
- **Doxygen Documentation** — permanent engineering documentation associated with the source code.
- **Memories** (`/.memories`) — local development knowledge and working state.
- **Reports** (`/REPORTS.md`) — unresolved matters requiring attention from the responsible Engineer.

Memories and Reports are local development workflow artifacts excluded from version control through `.gitignore`. They do not replace project documentation.

## Processes Map

- [Memorizing](processes/memorizing.md): Preserving, organizing, validating, maintaining and retrieving local development knowledge and working state.
- [Reporting](processes/reporting.md): Documenting, maintaining and communicating unresolved matters requiring the responsible Engineer's attention.

## Guideline Map

- [Code General](guidelines/codeGeneral.md): General guidelines.
- [Code Style](guidelines/codeStyle.md): Naming, source layout, and formatting. Applies to every code change.
- [Code Syntax](guidelines/codeSyntax.md): Declarations, attributes, types, initialization, calls, and friendship. Applies to C++ code changes.
- [Concurrency](guidelines/concurrency.md): Lock ownership and scope, shared data, lifetime across threads, and atomic state. Applies when execution can overlap across threads or callbacks.
- [Doxygen Documentation](guidelines/doxygenDocumentation.md): Documentation structure, content, tag applicability, and conventions for source files, abstractions, functions, enums, friends, and concepts, including concurrency, locking, test coverage, and technical debt. Applies when adding or modifying these elements, their behavior, or their documentation, regardless of API visibility.
- [File Organization](guidelines/fileOrganization.md): Inlinable library layout, structure of .inl files, and test compilation units.
- [Logging](guidelines/logging.md): Logging macro selection, level semantics, message grammar, and value formatting. Applies when adding or modifying logs.

## Code Review Requirements

For every pull request or code review:

- Agents must determine which Guidelines apply to the changed code.
- Agents must evaluate the changed code against each applicable Guideline at its declared severity, applying engineering judgment to justified deviations from recommendations.
- Agents must report each material violation with the relevant Guideline link and a concise, concrete explanation.
- Agents must verify concurrency, ownership, protocol parsing, error handling, logging, and documentation where the change makes them relevant.
- Agents must verify tests or test metadata when behavior changes or coverage is added.
- Agents must not report or require fixes for unrelated, pre-existing deviations unless they directly affect the changed code or introduce a regression.

## Engineering Approach

- Before editing, Agents must examine the relevant code, interfaces, call sites and tests to understand the existing design.
- Agents must investigate missing context in the repository and handle unresolved intent or engineering policy decisions according to the [Reporting Process](processes/reporting.md).
- Agents must preserve established architecture, behavior, and intentional implementation trade-offs unless the task explicitly authorizes changing them.
- If changes outside the authorized scope appear necessary, Agents must explain the rationale and request explicit approval from the Engineer before proceeding with those changes.
- Changes should be minimal and focused.
- Agents must not perform unrelated refactoring or change unrelated existing code solely to enforce style preferences.
- Code behavior must be explicit, as required by [Explicit behavior](guidelines/codeGeneral.md#explicit-behavior).
- The simplest clear solution is preferred.
- Unnecessary abstractions should be avoided.
- Agents must prioritize explicitness over minimizing comments and follow [Comments](guidelines/codeSyntax.md#comments).
- Redundant explanations should be avoided; comment quantity is not a measure of code quality.
- In the task completion summary, Agents must briefly state significant decisions, their rationale, limitations, and unresolved Guideline ambiguities.

## Git Workflow

Git stashes represent changes explicitly reviewed and preserved by an Engineer.

- Agents must not create, modify, apply, pop, drop, or otherwise manipulate Git stashes without explicit authorization from the Engineer.
- Agents may inspect Git stashes, including listing them and reading their contents, provided these operations do not modify the stashes or the working tree.
- Agent-generated changes must remain available for engineering review.
- An Engineer must make the decision to preserve reviewed changes in a Git stash.
