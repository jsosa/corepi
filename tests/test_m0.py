"""Host unit tests; no bitcoind or cryptographic testing implied."""
import copy
from decimal import Decimal
import json
import unittest
from m0_regtest import check_fixture, expect_rpc_error, Failure, parse_response, RpcError


class FixtureTests(unittest.TestCase):
    def setUp(self):
        self.fixture = {"psbt_version": 0,
                        "tx": {"vin": [{"txid": "fixture", "vout": 0}],
                                "vout": [{"scriptPubKey": {"address": "recipient"}, "value": Decimal("1")},
                                         {"scriptPubKey": {"address": "change"}, "value": Decimal("0.99999")}]},
                        "inputs": [{"witness_utxo": {"amount": Decimal("2")}}], "fee": Decimal("0.00001")}

    def check(self, fixture):
        return check_fixture(fixture, ("fixture", 0), "recipient", "change", Decimal("2"))

    def test_valid_fixture(self):
        self.assertEqual(self.check(self.fixture), self.fixture["tx"])

    def test_requires_psbt_v0(self):
        self.fixture["psbt_version"] = 2
        with self.assertRaises(Failure): self.check(self.fixture)
        del self.fixture["psbt_version"]
        with self.assertRaises(Failure): self.check(self.fixture)

    def test_rejects_wrong_prevout(self):
        self.fixture["tx"]["vin"][0]["vout"] = 1
        with self.assertRaises(Failure): self.check(self.fixture)

    def test_rejects_wrong_recipient(self):
        self.fixture["tx"]["vout"][0]["scriptPubKey"]["address"] = "other"
        with self.assertRaises(Failure): self.check(self.fixture)

    def test_rejects_wrong_sighash(self):
        self.fixture["inputs"][0]["sighash"] = "NONE"
        with self.assertRaises(Failure): self.check(self.fixture)

    def test_rejects_existing_signature(self):
        self.fixture["inputs"][0]["partial_signatures"] = {"key": "signature"}
        with self.assertRaises(Failure): self.check(self.fixture)

    def test_rejects_missing_utxo(self):
        self.fixture["inputs"] = [{}]
        with self.assertRaises(Failure): self.check(self.fixture)

    def test_rejects_bad_fee(self):
        for value in (None, Decimal("0"), Decimal("0.1"), Decimal("0.00002")):
            fixture = copy.deepcopy(self.fixture)
            fixture["fee"] = value
            with self.subTest(value=value), self.assertRaises(Failure): self.check(fixture)

    def test_rejects_wrong_amount(self):
        self.fixture["tx"]["vout"][0]["value"] = Decimal("0.9")
        with self.assertRaises(Failure): self.check(self.fixture)


class RpcTests(unittest.TestCase):
    def test_decimal_response(self):
        self.assertEqual(parse_response(b'{"id":"corepi-m0","result":0.00001}', "test"), Decimal("0.00001"))

    def test_redacted_rpc_error(self):
        with self.assertRaises(RpcError) as error:
            parse_response(json.dumps({"id": "corepi-m0", "error": {"code": -14, "message": "secret"}}), "test")
        self.assertNotIn("secret", str(error.exception))
        self.assertEqual(error.exception.code, -14)

    def test_rejects_malformed_response(self):
        for raw in (b'bad json', b'[]', b'{"id":"wrong","result":1}'):
            with self.subTest(raw=raw), self.assertRaises(Failure): parse_response(raw, "test")

    def test_expect_error_requires_exact_code(self):
        def reject(): raise RpcError("test", -14)
        expect_rpc_error(reject, -14)
        with self.assertRaises(Failure): expect_rpc_error(reject, -13)
        with self.assertRaises(Failure): expect_rpc_error(lambda: True, -14)


if __name__ == "__main__": unittest.main()
