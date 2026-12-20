--- @meta

--- KISO namespace.
--- @class kiso
kiso = {}

--- Contains all the global callbacks that can register to. Only the main thread has access to registering/unregistering
--- callbacks.
---
--- You can use `table.insert(list, value)` to register a function into the callbacks.
--- You can also use `table.remove(list, pos)` to unregister a function or clear the table to clear all the registered
--- callbacks. For a callback that only accept one function, you can override the variable itself to define what it
--- should do.
---
--- The callbacks are looped through in the similar way as pairs() except for onExit.
--- @class kisoCallbacks
kiso.callbacks = {}

--- @type fun(deltaTime: number)[]
--- Every function in this table gets called repeatedly by KISO right after the entry point
--- finish executing. The callbacks will not be called if the program is exiting. deltaTime unit is in second.
---
--- It is recommended to use this callback instead of preUpdate or postUpdate as those are intended for libraries and
--- modules.
kiso.callbacks.update = {}

--- @type fun(deltaTime: number)[]
--- The same as update callback but runs before it.
kiso.callbacks.preUpdate = {}

--- @type fun(deltaTime: number)[]
--- The same as update callback but runs after it.
kiso.callbacks.postUpdate = {}

--- @type fun(code: integer)[]
--- Every function in this table gets called from the last to first order after the application is exiting.
--- The function can accept an argument being the exit code of the program. Every callbacks are guaranteed be executed
--- even if one of the callback errored. Error inside this callback are not handled.
--- @see kiso.exit
kiso.callbacks.onExit = {}

--- This function runs after the program being requested to exit.
--- The most typical way to use it is to run `kiso.exit(code)` if nothing is stopping the exit request.
--- If this is not defined then the program will automatically exit upon a request as for the default callback provided
--- by KISO. But if this is set to nil, the program will abort.
--- @type fun(requestType: kisoExitRequestTypeEnum)
kiso.callbacks.onExitRequest = nil

--- This function runs after lua interpreter encountered an error or an invalid use of KISO API.
--- It is the function's responsibility to run one of the available in this function because KISO will not automatically
--- exit the program.
--- If any error occurred in this function, KISO will automatically run `kiso.abort(code)`.
--- @type fun(errorMessage: string)
kiso.callbacks.onError = nil

--- @alias kisoVersion { ["major"]: integer, ["minor"]: integer, ["patch"]: integer, ["gitCommitHash"]: string, ["gitBranch"]: string }

--- Gets the version of KISO this project was built/run from.
--- @return kisoVersion Version
function kiso.getVersion() end

--- @alias kisoProgramArgs string[]

--- Gets the program arguments that were passed typically through command lines.
--- @return kisoProgramArgs Arguments
function kiso.getArgs() end

--- Sleeps and halt the current thread for a specified seconds
--- @param timeInSeconds number
function kiso.sleep(timeInSeconds) end

--- Gets a Monotonic system-wide clock time.
--- @return number monotonicTime
function kiso.getMonotonicTime() end

--- Set how fast does the callbacks get called per second. KISO will not limit the rate by default, consuming CPU
--- and resources. It is advised to set a limit to this. This will apply to every callbacks as every callbacks
--- are handled right before the update callback in the main thread except for a certain callback such as `onError`.
--- Use `0` or any negative rate to disable the limit.
--- @param rate integer Limit of the callbacks rate per second.
--- @see kiso.getLimitCallbacksRate
function kiso.setLimitCallbacksRate(rate) end

--- Set how fast does the callbacks get called per second.
--- @return integer RateLimit rate Limit of the callbacks rate per second.
--- @see kiso.setLimitCallbacksRate
function kiso.getLimitCallbacksRate() end

--- Stops every ongoing operations and calls every registered onExit callbacks then close the program with the specified
--- exit code. This function will wait until every ongoing operation, and onExit callbacks finished running.
--- This function will never return.
--- @param code integer Exit code of the program.
--- @see kiso.callbacks.onExit
--- @see kiso.abort to exit without calling any onExit functions
function kiso.exit(code) end

--- Does the same as `kiso.exit(code)` but will not call functions registered inside onExit. However KISO will still
--- wait for all ongoing operation to finish.
--- This function will never return.
--- @param code integer Exit code of the program.
--- @see kiso.callbacks.onExit
function kiso.abort(code) end

--- Kills the program immediately without waiting for anything and everything. This is a very destructive function when
--- used wrong. This can and will interrupt and abruptly stop any ongoing operation without cleaning up, even for KISO
--- itself too.
--- @param code integer Exit code of the program.
--- @see kiso.abort
function kiso.kill(code) end

---Searches a semicolon-separated list of path templates inside the KAF archive.
---@param name string Module name (e.g., `"foo.bar"`).
---@param path_templates string Semicolon-separated templates with `?` placeholders.
---@param sep? string Separator character in `name` to replace (defaults to `"."`).
---@param rep? string Replacement string for `sep` (defaults to `"/"`).
---@return string? filepath The resolved KAF path if found, or `nil`.
---@return string? err Formatted error list of attempted paths if not found.
function kiso.searchKaf(name, path_templates, sep, rep) end

--- Loads and returns the content of a file at the specified path inside the current KAF.
--- Returns nil if the file is empty or an error occurs while loading it.
--- @param path string Path to the file to read relative to the root of KAF.
--- @return string? Content Content of the file, or nil if empty or unable to load.
function kiso.readKaf(path) end

--- Check if path exists inside KAF.
--- @param path string Path to the file to check relative to the root of KAF.
--- @return boolean isExists Whether the file exists or not.
function kiso.kafExists(path) end

--- Extracts a native library from the current KAF into a temporary file and returns its real filesystem path.
---
--- This is useful when loading native libraries, as native library loaders generally require a filesystem path.
---
--- Returns nil if the file cannot be found, extracted, or written.
--- @param path string Path to the native library inside the KAF.
--- @return string? Path path Absolute filesystem path to the extracted library.
function kiso.getLibRealPath(path) end

--- Gets current working directory.
---
--- Returns nil on failure.
--- @return string? Path Path to current working directory.
function kiso.getCurrentWorkingDirectory() end

--- Sets current working directory.
---
--- Returns the path parameter on success and nil on failure.
--- @param path string Path to set the current working directory to.
--- @return string? Path Path to new current working directory.
function kiso.setCurrentWorkingDirectory(path) end

--- Defines the search paths used to locate modules within the current KAF.
--- Works similarly to Lua's package.path, but searches inside the current KAF instead.
--- @type string
kiso.path = ""

--- Defines the search paths used to locate native libraries within the current KAF.
--- Works similarly to Lua's package.cpath, but searches inside the current KAF instead.
--- @type string
kiso.cpath = ""

--- KISO enumerators.
--- @class kisoEnum
kiso.enum = {}

--- Different type of the exit request.
--- @enum kisoExitRequestTypeEnum
kiso.enum.exitRequestType = {
    --- Interruption sent by the user. This is an equivalent to SIGINT in Unix and such.
    Interrupt = 2,
    --- Termination request. This is an equivalent to SIGTERM in Unix and such.
    Terminate = 15,
}
