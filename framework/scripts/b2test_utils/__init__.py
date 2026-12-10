#!/usr/bin/env python3

##########################################################################
# basf2 (Belle II Analysis Software Framework)                           #
# Author: The Belle II Collaboration                                     #
#                                                                        #
# See git log for contributors and copyright holders.                    #
# This file is licensed under LGPL-3.0, see LICENSE.md.                  #
##########################################################################

"""
b2test_utils - Helper functions useful for test scripts
-------------------------------------------------------

This module contains functions which are commonly needed for tests like changing
log levels or switching to an empty working directory
"""

import sys
import os
import tempfile
from contextlib import contextmanager
from collections import OrderedDict
import multiprocessing
import basf2
import subprocess
import re
from b2test_utils import logfilter


def skip_test(reason, py_case=None):
    """Skip a test script with a given reason. This function will end the script
    and not return.

    This is intended for scripts to be run in :ref:`b2test-scripts
    <b2test-scripts>` and will flag the script as skipped with the given reason
    when tests are executed.

    Useful if the test depends on some external condition like a web service and
    missing this dependency should not fail the test run.

    Parameters:
        reason (str): the reason to skip the test.
        py_case (unittest.TestCase): if this is to be skipped within python's
            native unittest then pass the TestCase instance
    """
    if py_case:
        py_case.skipTest(reason)
    else:
        print(f"TEST SKIPPED: {reason}", file=sys.stderr, flush=True)
    sys.exit(1)


def require_file(filename, data_type="", py_case=None):
    """Check for the existence of a test input file before attempting to open it.
    Skips the test if not found.

    Wraps `basf2.find_file` for use in test scripts run as
    :ref`b2test-scripts <b2test-scripts>`

    Parameters:
        filename (str): relative filename to look for, either in a central place or in the current working directory
        data_type (str): case insensitive data type to find.  Either empty string or one of ``"examples"``, ``"validation"``
          or ``"starterkit"``.
        py_case (unittest.TestCase): if this is to be skipped within python's native unittest then pass the TestCase instance

    Returns:
        Full path to the test input file
    """
    try:
        fullpath = basf2.find_file(filename, data_type, silent=False)
    except FileNotFoundError as fnf:
        skip_test(f'Cannot find: {fnf.filename}', py_case)
    return fullpath


@contextmanager
def set_loglevel(loglevel):
    """
    temporarily set the log level to the specified `LogLevel <basf2.LogLevel>`. This returns a
    context manager so it should be used in a ``with`` statement:

    >>> with set_log_level(LogLevel.ERROR):
    >>>     # during this block the log level is set to ERROR
    """
    old_loglevel = basf2.logging.log_level
    basf2.set_log_level(loglevel)
    try:
        yield
    finally:
        basf2.set_log_level(old_loglevel)


@contextmanager
def show_only_errors():
    """temporarily set the log level to `ERROR <LogLevel.ERROR>`. This returns a
    context manager so it should be used in a ``with`` statement

    >>> with show_only_errors():
    >>>     B2INFO("this will not be shown")
    >>> B2INFO("but this might")
    """
    with set_loglevel(basf2.LogLevel.ERROR):
        yield


def configure_logging_for_tests(user_replacements=None, replace_cdb_provider=True):
    """
    Change the log system to behave a bit more appropriately for testing scenarios:

    1. Simplify log message to be just ``[LEVEL] message``
    2. Disable error summary, just additional noise
    3. Intercept all log messages and replace

        * the current working directory in log messaged with ``${cwd}``
        * the current release version with ``${release_version}``
        * the current default globaltags with ``${default_globaltag}``
        * the contents of the following environment variables with their name
          (or the listed replacement string):

            - :envvar:`BELLE2_TOOLS`
            - :envvar:`BELLE2_RELEASE_DIR` with ``BELLE2_SOFTWARE_DIR``
            - :envvar:`BELLE2_LOCAL_DIR` with ``BELLE2_SOFTWARE_DIR``
            - :envvar:`BELLE2_EXTERNALS_DIR`
            - :envvar:`BELLE2_VALIDATION_DATA_DIR`
            - :envvar:`BELLE2_EXAMPLES_DATA_DIR`
            - :envvar:`BELLE2_BACKGROUND_DIR`
            - :envvar:`BELLE2_CONDB_METADATA`

    Parameters:
        user_replacements (dict(str, str)): Additional strings and their replacements to replace in the output
        replace_cdb_provider (bool): If False, it does not replace the conditions database metadata provider with
          `BELLE2_CONDB_METADATA` (necessary for some specific tests)

    Warning:
        This function should be called **after** switching directory to replace the correct directory name

    .. versionadded:: release-04-00-00
    """
    basf2.logging.reset()
    basf2.logging.enable_summary(False)
    basf2.logging.enable_python_logging = True
    basf2.logging.add_console()
    # clang prints namespaces differently so no function names. Also let's skip the line number,
    # we don't want failing tests just because we added a new line of code. In fact, let's just see the message
    for level in basf2.LogLevel.values.values():
        basf2.logging.set_info(level, basf2.LogInfo.LEVEL | basf2.LogInfo.MESSAGE)

    # now create dictionary of string replacements. Since each key can only be
    # present once order is kind of important so the less portable ones like
    # current directory should go first and might be overridden if for example
    # the BELLE2_LOCAL_DIR is identical to the current working directory
    replacements = OrderedDict()
    try:
        replacements[basf2.version.get_version()] = "${release_version}"
    except Exception:
        pass
    replacements[", ".join(basf2.conditions.default_globaltags)] = "${default_globaltag}"
    # add a special replacement for the CDB metadata provider, since it's not set via env. variable
    # use the first metadata provider in the list for the replacement
    if replace_cdb_provider and len(basf2.conditions.metadata_providers) > 0:
        replacements[basf2.conditions.metadata_providers[0]] = "${BELLE2_CONDB_METADATA}"
    # Let's be lazy and take the environment variables from the docstring so we don't have to repeat them here
    for env_name, replacement in re.findall(":envvar:`(.*?)`(?:.*``(.*?)``)?", configure_logging_for_tests.__doc__):
        if not replacement:
            replacement = env_name
        if env_name in os.environ:
            # replace path from the environment with the name of the variable. But remove a trailing slash or whitespace so that
            # the output doesn't depend on whether there is a tailing slash in the environment variable
            replacements[os.environ[env_name].rstrip('/ ')] = f"${{{replacement}}}"

    if user_replacements is not None:
        replacements.update(user_replacements)
    # add cwd only if it doesn't overwrite anything ...
    replacements.setdefault(os.getcwd(), "${cwd}")
    sys.stdout = logfilter.LogReplacementFilter(sys.__stdout__, replacements)


@contextmanager
def working_directory(path):
    """temporarily change the working directory to path

    >>> with working_directory("testing"):
    >>>     # now in subdirectory "./testing/"
    >>> # back to parent directory

    This function will not create the directory for you. If changing into the
    directory fails a `FileNotFoundError` will be raised.
    """
    dirname = os.getcwd()
    try:
        os.chdir(path)
        yield
    finally:
        os.chdir(dirname)


@contextmanager
def clean_working_directory():
    """Context manager to create a temporary directory and directly us it as
    current working directory. The directory will automatically be deleted after
    the with context is left.

    >>> with clean_working_directory() as dirname:
    >>>     # now we are in an empty directory, name is stored in dirname
    >>>     assert(os.listdir() == [])
    >>> # now we are back where we were before
    """
    with tempfile.TemporaryDirectory() as tempdir:
        with working_directory(tempdir):
            yield tempdir


@contextmanager
def local_software_directory():
    """Context manager to make sure we are executed in the top software
    directory by switching to $BELLE2_LOCAL_DIR or $BELLE2_RELEASE_DIR.

    >>> with local_software_directory():
    >>>    assert(os.listdir().contains("analysis"))
    """
    directory = os.environ.get("BELLE2_LOCAL_DIR", os.environ.get("BELLE2_RELEASE_DIR", None))
    if directory is None:
        raise RuntimeError("Cannot find Belle II software directory, "
                           "have you setup the software correctly?")

    with working_directory(directory):
        yield directory


def run_in_subprocess(*args, target, **kwargs):
    """Run the given ``target`` function in a child process using `multiprocessing.Process`

    This avoids side effects: anything done in the target function will not
    affect the current process. This is mostly useful for test scripts as
    ``target`` can emit a `FATAL <LogLevel.FATAL>` error without killing script execution.

    It will return the exitcode of the child process which should be 0 in case of no error
    """
    process = multiprocessing.Process(target=target, args=args, kwargs=kwargs)
    process.start()
    process.join()
    return process.exitcode


def safe_process(*args, **kwargs):
    """Run `basf2.process` with the given path in a child process using
    `multiprocessing.Process`

    This avoids side effects (`safe_process` can be safely called multiple times)
    and doesn't kill this script even if a segmentation violation or a `FATAL
    <LogLevel.FATAL>` error occurs during processing.

    It will return the exitcode of the child process which should be 0 in case of no error
    """
    return run_in_subprocess(target=basf2.process, *args, **kwargs)


def check_error_free(tool, toolname, package, filter=lambda x: False, toolopts=None):
    """Calls the ``tool`` with argument ``package`` and check that the output is
    error-free. Optionally ``filter`` the output in case of error messages that
    can be ignored.

    In case there is some output left, then prints the error message and exits
    (failing the test).

    The tool does not have to be part of the basf2 externals/tools: any command
    can be given as a list of arguments, so tools can be run through a package
    runner such as ``uvx``::

        check_error_free(["uvx", "-q", "--from", "some-linter==1.2.3", "some-linter"],
                         "some-linter", "framework")

    See `check_codespell` for the spelling check, which is shared by several
    packages.

    Warnings:
        If the test is skipped or the test contains errors this function does
        not return but will directly end the program.

    Arguments:
        tool(str | list(str)): executable to call, or the full command used to
           invoke it as a list of arguments if it needs extra arguments of its
           own (e.g. when run through ``uvx``).
        toolname(str): human readable name of the tool
        package(str): package to run over. Also the first argument to the tool
        filter: function which gets called for each line of output and
           if it returns True the line will be ignored.
        toolopts(list(str)): extra options to pass to the tool.
    """

    if "BELLE2_LOCAL_DIR" not in os.environ and "BELLE2_RELEASE_DIR" not in os.environ:
        skip_test("No release is setup")

    args = [tool] if isinstance(tool, str) else list(tool)
    if toolopts:
        args += toolopts
    if package is not None:
        args += [package]

    with local_software_directory():
        try:
            output = subprocess.check_output(args, encoding="utf8", stderr=subprocess.STDOUT)
        except FileNotFoundError:
            skip_test(f"Cannot run {toolname}: {args[0]} was not found on PATH")
        except subprocess.CalledProcessError as error:
            print(error)
            output = error.output

    clean_log = [e for e in output.splitlines() if e and not filter(e)]
    if len(clean_log) > 0:
        subject = f"{package} package" if package is not None else "repository"
        print(f"""\
The {subject} has some {toolname} issues, which is now not allowed.
Please run:

  $ {" ".join(args)}

and fix any issues you have introduced. Here is what {toolname} found:\n""")
        print("\n".join(clean_log))
        sys.exit(1)


# Version of codespell used by `check_codespell`. It is pinned so the dictionary
# which is applied to the packages cannot change by itself: bump it deliberately
# when a new codespell is wanted, so all packages get it at the same time.
CODESPELL_VERSION = "2.4.3"


def check_codespell(package, toolopts=None):
    """Calls codespell on the given ``package`` and check that it finds no
    spelling mistakes, see `check_error_free`.

    codespell is not part of the basf2 externals/tools, so it is run from a
    throw-away environment with ``uvx`` (uv itself comes from the externals) at
    the version pinned in ``CODESPELL_VERSION``.

    Warnings:
        If the test is skipped or the test contains errors this function does
        not return but will directly end the program.

    Arguments:
        package(str): package to run over. Also the first argument to codespell
        toolopts(list(str)): extra options to pass to codespell, for example
           ``["--config", "analysis/.codespellrc"]``
    """
    # '-q' keeps uv quiet on stderr, which is merged into the checked output
    check_error_free(["uvx", "-q", "--from", f"codespell=={CODESPELL_VERSION}", "codespell"],
                     "codespell", package, toolopts=toolopts)


def changed_files(*paths):
    """Return the files which the current branch changed with respect to the
    branch it is going to be merged into.

    That is the merge request target branch for merge request pipelines, and
    ``main`` otherwise.

    Arguments:
        paths(str): restrict the returned files to these paths, relative to the
           top software directory. If empty, all changed files are returned.

    Returns:
        A list of paths, or ``None`` if the changes cannot be determined, for
        example in a central release, or if there is no ``origin/<target>``
        reference to compare against.
    """
    directory = os.environ.get("BELLE2_LOCAL_DIR")
    if not directory:
        return None
    target = os.environ.get("CI_MERGE_REQUEST_TARGET_BRANCH_NAME", "main")
    try:
        # '...' makes git compare against the merge base with the target branch,
        # so changes which only happened in the target branch are not reported
        changed = subprocess.run(["git", "-C", directory, "diff", "--name-only",
                                  f"origin/{target}...HEAD", "--", *paths],
                                 check=True, capture_output=True, text=True).stdout
    except (OSError, subprocess.CalledProcessError):
        return None
    return changed.split()


def require_changes(*paths, reason=None):
    """Skip the test on CI unless the current branch changed something in the
    given ``paths`` with respect to the branch it is going to be merged into,
    see `changed_files`.

    This is intended for checks which are only worth running when the code they
    look at could have changed.

    The test is never skipped when running locally, and it is also not skipped
    if the changes cannot be determined: a check must never be silently skipped
    because of missing git information.

    Arguments:
        paths(str): paths relative to the top software directory, for example
           ``"hlt"``
        reason(str): reason to report when skipping the test. Defaults to a
           message listing the given ``paths``
    """
    if not is_ci() or changed_files(*paths) != []:
        return
    if reason is None:
        reason = f"No files in {', '.join(paths)} changed since main, nothing to check"
    skip_test(reason)


def get_streamer_checksums(objects):
    """
    Extract the version and streamer checksum of the C++ objects in the given list
    by writing them all to a TMemFile and getting back the streamer info list
    automatically created by ROOT afterwards.
    Please note, that this list also includes the streamer infos of all
    base objects of the objects you gave.

    Returns a dictionary object name -> (version, checksum).
    """
    # Always avoid the top-level 'import ROOT'.
    import ROOT  # noqa

    # Write out the objects to a mem file
    f = ROOT.TMemFile("test_mem_file", "RECREATE")
    f.cd()

    for o in objects:
        o.Write()
    f.Write()

    # Go through all streamer infos and extract checksum and version
    streamer_checksums = dict()
    for streamer_info in f.GetStreamerInfoList():
        if not isinstance(streamer_info, ROOT.TStreamerInfo):
            continue
        streamer_checksums[streamer_info.GetName()] = (streamer_info.GetClassVersion(), streamer_info.GetCheckSum())

    f.Close()
    return streamer_checksums


def get_object_with_name(object_name, root=None):
    """
    (Possibly) recursively get the object with the given name from the Belle2 namespace.

    If the object name includes a ".", the first part will be turned into an object (probably a module)
    and the function is continued with this object as the root and the rest of the name.

    If not, the object is extracted via a getattr call.
    """
    if root is None:
        from ROOT import Belle2  # noqa
        root = Belle2

    if "." in object_name:
        namespace, object_name = object_name.split(".", 1)

        return get_object_with_name(object_name, get_object_with_name(namespace, root=root))

    return getattr(root, object_name)


def skip_test_if_light(py_case=None):
    """
    Skips the test if we are running in a light build (maybe this test tests
    some generation example or whatever)

    Parameters:
        py_case (unittest.TestCase): if this is to be skipped within python's
            native unittest then pass the TestCase instance
    """
    try:
        import generators  # noqa
    except ModuleNotFoundError:
        skip_test(reason="We're in a light build.", py_case=py_case)


def skip_test_if_central(py_case=None):
    """
    Skips the test if we are using a central release (and have no local
    git repository)

    Parameters:
        py_case (unittest.TestCase): if this is to be skipped within python's
            native unittest then pass the TestCase instance
    """
    if "BELLE2_RELEASE_DIR" in os.environ:
        skip_test(reason="We're in a central release.", py_case=py_case)


def print_belle2_environment():
    """
    Prints all the BELLE2 environment variables on the screen.
    """
    basf2.B2INFO('The BELLE2 environment variables are:')
    for key, value in sorted(dict(os.environ).items()):
        if 'BELLE2' in key.upper():
            print(f'  {key}={value}')


@contextmanager
def temporary_environment(**environ):
    """
    Context manager that temporarily sets environment variables
    for the current process. Inspired by https://stackoverflow.com/a/34333710

    >>> with temporary_environment(BELLE2_TEMP_DIR='/tmp/belle2'):
    ...   "BELLE2_TEMP_DIR" in os.environ
    True

    >>> "BELLE2_TEMP_DIR" in os.environ
    False

    Args:
        **environ: Arbitrary keyword arguments specifying environment
                   variables and their values.
    """
    old_environ = dict(os.environ)
    os.environ.update(environ)
    try:
        yield
    finally:
        os.environ.clear()
        os.environ.update(old_environ)


def is_ci() -> bool:
    """
    Returns true if we are running a test on our CI system (currently GitLab pipeline).
    The 'BELLE2_IS_CI' environment variable is set on CI only when the unit
    tests are run.
    """
    return os.environ.get("BELLE2_IS_CI", "no").lower() in [
        "yes",
        "1",
        "y",
        "on",
    ]


def get_test_nproc(default: int = 4) -> int:
    """
    Returns the number of parallel jobs that a single test may use internally
    (e.g. ``-j`` for cppcheck or sphinx). It is taken from the
    'BELLE2_TEST_NPROC' environment variable, which can be set on CI, and
    falls back to ``default`` if the variable is not defined or empty.
    """
    value = os.environ.get("BELLE2_TEST_NPROC", "").strip()
    if not value:
        return default
    nproc = int(value)
    if nproc < 1:
        raise ValueError(f"BELLE2_TEST_NPROC must be a positive integer, got '{value}'")
    return nproc


def is_cdb_down() -> bool:
    """
    Returns true if the Conditions Database (CDB) is currently unavailable or slow to respond.
    The 'BELLE2_IS_CDB_DOWN' environment variable can be used to dynamically exclude some
    tests that rely on the CDB in case of problems.
    """
    return os.environ.get("BELLE2_IS_CDB_DOWN", "no").lower() in [
        "yes",
        "1",
        "y",
        "on",
    ]


def is_rundb_down() -> bool:
    """
    Returns true if the RunDB is currently unavailable or slow to respond.
    The 'BELLE2_IS_RUNDB_DOWN' environment variable can be used to dynamically exclude some
    tests that rely on the RunDB in case of problems.
    """
    return os.environ.get("BELLE2_IS_RUNDB_DOWN", "no").lower() in [
        "yes",
        "1",
        "y",
        "on",
    ]
