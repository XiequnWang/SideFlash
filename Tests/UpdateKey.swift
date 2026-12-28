import Foundation
import CryptoKit
let key = Curve25519.Signing.PrivateKey()
FileHandle.standardOutput.write(key.rawRepresentation + key.publicKey.rawRepresentation)
