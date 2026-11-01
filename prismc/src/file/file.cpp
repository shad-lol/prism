
/*   Copyright 2026 Prism Compiler Authors
 *
 *   Licensed under the Apache License, Version 2.0 (the "License");
 *   you may not use this file except in compliance with the License.
 *   You may obtain a copy of the License at
 *
 *   http://www.apache.org/licenses/LICENSE-2.0
 *
 *   Unless required by applicable law or agreed to in writing, software
 *   distributed under the License is distributed on an "AS IS" BASIS,
 *   WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 *   See the License for the specific language governing permissions and
 *   limitations under the License.
 */

#include <file/file.hpp>

#include <fstream>

namespace prismc {

	uint16_t File::load(const std::filesystem::path& path) {
		this->path = path;

		std::error_code errc;
		auto status = std::filesystem::status(path, errc);

		if (errc) {
            if (errc == std::make_error_code(std::errc::no_such_file_or_directory)) {
                return diag.log(err::FatalFileNotFound, path.string());
            }

            if (errc == std::make_error_code(std::errc::permission_denied)) {
                return diag.log(err::ErrAccessDenied, path.string());
			}

			return diag.log(err::ErrOsStatusFailed, path.string());
		}

		if (!std::filesystem::exists(status)) {
			return diag.log(err::FatalFileNotFound, path.string());
		}

		if (std::filesystem::is_directory(status)) {
			return diag.log(err::ErrPathIsDirectory, path.string());
		}

		std::ifstream file(path, std::ios::in | std::ios::binary);
		if (!file.is_open()) {
			return diag.log(err::ErrFileLockedOrUnavailable, path.string());
		}

		std::ostringstream buffer;
		buffer << file.rdbuf();

		if (file.bad()) {
			return diag.log(err::ErrStreamReadFailure, path.string());
		}

		this->code = buffer.str();

		return err::Success;
	}

}