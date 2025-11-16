-- ================================================================
-- Workflow Engine V4 Schema (PostgreSQL)
-- Hierarchy: DEFINITION (Content) → VERSION (Release) → PROCESS (Instance)
-- ================================================================

-- --- 1. Table: definitions ---
-- Stores the blueprint/template content (XML).
CREATE TABLE IF NOT EXISTS definitions (
    id SERIAL PRIMARY KEY,                                -- Unique ID for the specific XML template content
    name VARCHAR(255) NOT NULL,                           -- e.g., "Onboarding"
    status VARCHAR(50) NOT NULL,                          -- e.g., "Active", "Deprecated"
    description VARCHAR(255),

    creation_date TIMESTAMP WITH TIME ZONE DEFAULT CURRENT_TIMESTAMP,
    created_by VARCHAR(255) DEFAULT 'SYSTEM',
    last_modification_date TIMESTAMP WITH TIME ZONE DEFAULT CURRENT_TIMESTAMP,
    last_modified_by VARCHAR(255) DEFAULT 'SYSTEM'
);

-- --- 2. Table: versions ---
-- Stores named, release-ready versions (e.g., "v1.0.1").
-- Each version links back to a single definition.
CREATE TABLE IF NOT EXISTS versions (
    id SERIAL PRIMARY KEY,                                -- Unique ID for this release
    name VARCHAR(255) NOT NULL,                           -- Human-readable nickname (e.g., "v1.0.0", "beta")
    fk_definition_id INTEGER NOT NULL,                    -- Foreign key to definitions
    number INTEGER NOT NULL,                              -- Sequential version number for the definition
    content XML,                                          -- Stores the full XML file content

    creation_date TIMESTAMP WITH TIME ZONE DEFAULT CURRENT_TIMESTAMP,
    created_by VARCHAR(255) DEFAULT 'SYSTEM',
    last_modification_date TIMESTAMP WITH TIME ZONE DEFAULT CURRENT_TIMESTAMP,
    last_modified_by VARCHAR(255) DEFAULT 'SYSTEM',

    -- Constraints
    UNIQUE (fk_definition_id, number),                    -- Ensures version numbers are unique per definition
    UNIQUE (fk_definition_id, name),                      -- Ensures version names are unique per definition

    CONSTRAINT fk_definition
        FOREIGN KEY (fk_definition_id)
        REFERENCES definitions (id)
        ON DELETE RESTRICT                                -- Prevent deletion of a definition if it has versions
);

-- --- 3. Table: processes ---
-- Represents a single running instance of a workflow.
CREATE TABLE IF NOT EXISTS processes (
    id SERIAL PRIMARY KEY,                                -- Unique ID for the running instance
    fk_version_id INTEGER NOT NULL,                       -- Links to the specific version
    instance_status VARCHAR(50) NOT NULL,                 -- e.g., "Running", "Suspended", "Completed"

    creation_date TIMESTAMP WITH TIME ZONE DEFAULT CURRENT_TIMESTAMP,
    created_by VARCHAR(255) DEFAULT 'SYSTEM',
    last_modification_date TIMESTAMP WITH TIME ZONE DEFAULT CURRENT_TIMESTAMP,
    last_modified_by VARCHAR(255) DEFAULT 'SYSTEM',

    CONSTRAINT fk_version
        FOREIGN KEY (fk_version_id)
        REFERENCES versions (id)
        ON DELETE RESTRICT                                -- Prevent deletion of a version in use
);

-- --- 4. Table: events ---
-- Logs all actions and status changes related to a specific process instance.
CREATE TABLE IF NOT EXISTS events (
    id SERIAL PRIMARY KEY,
    fk_process_id INTEGER NOT NULL,                       -- Links to the running process instance
    message TEXT NOT NULL,
    type VARCHAR(50) NOT NULL,
    node_id VARCHAR(255) NOT NULL,

    creation_date TIMESTAMP WITH TIME ZONE DEFAULT CURRENT_TIMESTAMP,
    created_by VARCHAR(255) DEFAULT 'SYSTEM',
    last_modification_date TIMESTAMP WITH TIME ZONE DEFAULT CURRENT_TIMESTAMP,
    last_modified_by VARCHAR(255) DEFAULT 'SYSTEM',

    CONSTRAINT fk_process
        FOREIGN KEY (fk_process_id)
        REFERENCES processes (id)
        ON DELETE CASCADE                                 -- Deleting a process deletes its events
);

-- --- 5. Table: tokens ---
-- Represents a single unconsommed token from a workflow instance
CREATE TABLE IF NOT EXISTS tokens (
    id SERIAL PRIMARY KEY,                                -- Unique ID for the token
    fk_process_id INTEGER NOT NULL,                       -- Links to the specific process
    current_node VARCHAR(50) NOT NULL,                    -- ID of the node

    creation_date TIMESTAMP WITH TIME ZONE DEFAULT CURRENT_TIMESTAMP,
    created_by VARCHAR(255) DEFAULT 'SYSTEM',
    last_modification_date TIMESTAMP WITH TIME ZONE DEFAULT CURRENT_TIMESTAMP,
    last_modified_by VARCHAR(255) DEFAULT 'SYSTEM',

    CONSTRAINT fk_process
        FOREIGN KEY (fk_process_id)
        REFERENCES processes (id)
        ON DELETE CASCADE                                -- Deleting a process deletes its tokens
);

-- ================================================================
-- Indexes (for performance)
-- ================================================================
CREATE INDEX IF NOT EXISTS idx_versions_definition
    ON versions (fk_definition_id);

CREATE INDEX IF NOT EXISTS idx_processes_version
    ON processes (fk_version_id);

CREATE INDEX IF NOT EXISTS idx_events_process
    ON events (fk_process_id);

CREATE INDEX IF NOT EXISTS idx_tokens_process
    ON tokens (fk_process_id);
