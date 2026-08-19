/*
 * Copyright (C) 2026 The Android Open Source Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

package com.android.imsstack.its.util.bodyhelper;

import static android.telephony.ims.ImsCallForwardInfo.CDIV_CF_REASON_BUSY;
import static android.telephony.ims.ImsCallForwardInfo.CDIV_CF_REASON_NO_REPLY;
import static android.telephony.ims.ImsCallForwardInfo.CDIV_CF_REASON_NOT_REACHABLE;
import static android.telephony.ims.ImsCallForwardInfo.CDIV_CF_REASON_UNCONDITIONAL;

import static com.android.imsstack.its.util.bodyhelper.SscXmlTemplate.CF_QUERY_RESP_TEMPLATE;
import static com.android.imsstack.its.util.bodyhelper.SscXmlTemplate.CF_RULE_TEMPLATE;
import static com.android.imsstack.its.util.bodyhelper.SscXmlTemplate.CF_SECTION_TEMPLATE;
import static com.android.imsstack.its.util.bodyhelper.SscXmlTemplate.CF_SERV_CAP_TEMPLATE;
import static com.android.imsstack.its.util.bodyhelper.SscXmlTemplate.CW_TEMPLATE;
import static com.android.imsstack.its.util.bodyhelper.SscXmlTemplate.DEFAULT_CF_EXTRA_ACTIONS;
import static com.android.imsstack.its.util.bodyhelper.SscXmlTemplate.DEFAULT_CFU_EXTRA_ACTIONS;
import static com.android.imsstack.its.util.bodyhelper.SscXmlTemplate.DISABLED;
import static com.android.imsstack.its.util.bodyhelper.SscXmlTemplate.ENTIRE_DOC_TEMPLATE;
import static com.android.imsstack.its.util.bodyhelper.SscXmlTemplate.ICB_QUERY_RESP_TEMPLATE;
import static com.android.imsstack.its.util.bodyhelper.SscXmlTemplate.ICB_RULE_TEMPLATE;
import static com.android.imsstack.its.util.bodyhelper.SscXmlTemplate.ICB_SECTION_TEMPLATE;
import static com.android.imsstack.its.util.bodyhelper.SscXmlTemplate.OCB_QUERY_RESP_TEMPLATE;
import static com.android.imsstack.its.util.bodyhelper.SscXmlTemplate.OCB_RULE_TEMPLATE;
import static com.android.imsstack.its.util.bodyhelper.SscXmlTemplate.OCB_SECTION_TEMPLATE;
import static com.android.imsstack.its.util.bodyhelper.SscXmlTemplate.OIP_TEMPLATE;
import static com.android.imsstack.its.util.bodyhelper.SscXmlTemplate.OIR_TEMPLATE;
import static com.android.imsstack.its.util.bodyhelper.SscXmlTemplate.PRESENTATION_RESTRICTED;
import static com.android.imsstack.its.util.bodyhelper.SscXmlTemplate.RULE_ID_BAOC_AUDIO;
import static com.android.imsstack.its.util.bodyhelper.SscXmlTemplate.TIP_TEMPLATE;
import static com.android.imsstack.its.util.bodyhelper.SscXmlTemplate.TIR_TEMPLATE;
import static com.android.imsstack.its.util.bodyhelper.SscXmlTemplate.XMLNS_SS;

import android.telephony.ims.stub.ImsUtImplBase;

import com.android.imsstack.enabler.ssc.SscXmlFormat;

import java.util.LinkedHashMap;
import java.util.Map;

/**
 * A builder class to dynamically generate XML for Supplementary Service Control (SSC) tests
 * using templates from {@link SscXmlTemplate}.
 */
public class SscXmlBuilder {

    private boolean mCwActive = true;
    private boolean mCfActive = true;
    private int mNoReplyTimer = 25;

    private boolean mOipActive = true;
    private boolean mOirActive = true;
    private String mOirDefaultBehaviour = PRESENTATION_RESTRICTED;
    private boolean mTipActive = true;
    private boolean mTirActive = true;
    private String mTirDefaultBehaviour = PRESENTATION_RESTRICTED;
    private boolean mIcbActive = true;
    private boolean mOcbActive = true;

    // Use LinkedHashMap to preserve order of rules as in original XML
    private final Map<String, CfRuleState> mCfRules = new LinkedHashMap<>();
    private final Map<String, CbRuleState> mIcbRules = new LinkedHashMap<>();
    private final Map<String, CbRuleState> mOcbRules = new LinkedHashMap<>();

    private static class CfRuleState {
        final String mId;
        boolean mEnabled = true;
        String mMedia;
        String mCondition;
        String mTarget;
        String mExtraActions;

        CfRuleState(String id) {
            mId = id;
        }
    }

    private static class CbRuleState {
        final String mId;
        boolean mEnabled = false;
        String mCondition;
        String mMedia;

        CbRuleState(String id, String condition, String media) {
            mId = id;
            mCondition = condition;
            mMedia = media;
        }
    }

    public SscXmlBuilder() {
        initDefaultCfRules();
        initDefaultCbRules();
    }

    private void initDefaultCfRules() {
        // CD - no media
        addDefaultCfRule("call-diversion-unconditional", DISABLED, null, null, null,
                DEFAULT_CFU_EXTRA_ACTIONS);
        addDefaultCfRule("call-diversion-busy", DISABLED, "busy", null, "tel:+1234567890",
                DEFAULT_CF_EXTRA_ACTIONS);
        addDefaultCfRule("call-diversion-no-reply", DISABLED, "no-answer", null, "tel:+1234567890",
                DEFAULT_CF_EXTRA_ACTIONS);
        addDefaultCfRule("call-diversion-not-reachable", DISABLED, "not-reachable",
                null, "tel:+1234567890", DEFAULT_CF_EXTRA_ACTIONS);
        addDefaultCfRule("call-diversion-not-loggedin", DISABLED, "not-registered",
                null, "tel:+1234567890", DEFAULT_CF_EXTRA_ACTIONS);

        // CD - CFU audio
        addDefaultCfRule("call-diversion-unconditional-audio", DISABLED, null, "audio", "",
                DEFAULT_CFU_EXTRA_ACTIONS);

        // CD video
        addDefaultCfRule("call-diversion-unconditional-video", DISABLED, null, "video",
                "tel:+1234567890", DEFAULT_CFU_EXTRA_ACTIONS);
        addDefaultCfRule("call-diversion-busy-video", DISABLED, "busy", "video",
                "tel:+1234567890", DEFAULT_CF_EXTRA_ACTIONS);
        addDefaultCfRule("call-diversion-no-reply-video", DISABLED, "no-answer", "video",
                "tel:+1234567890", DEFAULT_CF_EXTRA_ACTIONS);
        addDefaultCfRule("call-diversion-not-reachable-video", DISABLED, "not-reachable",
                "video", "tel:+1234567890", DEFAULT_CF_EXTRA_ACTIONS);
        addDefaultCfRule("call-diversion-not-loggedin-video", DISABLED, "not-registered",
                "video", "tel:+1234567890", DEFAULT_CF_EXTRA_ACTIONS);
    }

    private void addDefaultCfRule(String id, boolean enabled, String condition, String media,
            String target, String extraActions) {
        CfRuleState rule = new CfRuleState(id);
        rule.mEnabled = enabled;
        rule.mCondition = condition;
        rule.mMedia = media;
        rule.mTarget = target;
        rule.mExtraActions = extraActions;
        mCfRules.put(id, rule);
    }

    private void initDefaultCbRules() {
        // ICB
        mIcbRules.put(SscXmlFormat.RULE_ID_BAIC,
                new CbRuleState(SscXmlFormat.RULE_ID_BAIC, null, null));
        mIcbRules.put(SscXmlFormat.RULE_ID_BIC_WR,
                new CbRuleState(SscXmlFormat.RULE_ID_BIC_WR, "roaming", null));
        mIcbRules.put(SscXmlFormat.RULE_ID_ACR,
                new CbRuleState(SscXmlFormat.RULE_ID_ACR, "anonymous", null));

        // OCB
        mOcbRules.put(RULE_ID_BAOC_AUDIO,
                new CbRuleState(RULE_ID_BAOC_AUDIO, null, "audio"));
        mOcbRules.put(SscXmlFormat.RULE_ID_BOIC,
                new CbRuleState(SscXmlFormat.RULE_ID_BOIC, "international", null));
        mOcbRules.put(SscXmlFormat.RULE_ID_BOIC_EXHC,
                new CbRuleState(SscXmlFormat.RULE_ID_BOIC_EXHC,
                        "international-exHC", null));
    }

    /**
     * Sets whether Call Waiting is active in the configuration.
     *
     * @param active {@code true} to activate Call Waiting, {@code false} otherwise
     * @return this builder instance
     */
    public SscXmlBuilder setCallWaiting(boolean active) {
        mCwActive = active;
        return this;
    }

    /**
     * Sets whether Call Forwarding is active in the configuration.
     *
     * @param active {@code true} to activate Call Forwarding, {@code false} otherwise
     * @return this builder instance
     */
    public SscXmlBuilder setCallForwardingActive(boolean active) {
        mCfActive = active;
        return this;
    }

    /**
     * Sets the No Reply Timer value for Call Forwarding.
     *
     * @param seconds the timer value in seconds
     * @return this builder instance
     */
    public SscXmlBuilder setNoReplyTimer(int seconds) {
        mNoReplyTimer = seconds;
        return this;
    }

    /**
     * Configures a specific Call Forwarding rule using Android reason constants.
     *
     * @param condition the Call Forwarding reason constant (e.g. CDIV_CF_REASON_*)
     * @param enabled {@code true} if the rule is enabled, {@code false} otherwise
     * @param target the forwarding target URI/number, or {@code null}
     * @return this builder instance
     */
    public SscXmlBuilder setCallForwarding(int condition, boolean enabled, String target) {
        String ruleId = mapConditionToRuleId(condition);
        if (ruleId == null) {
            throw new IllegalArgumentException(
                    "Unsupported or unmapped Call Forwarding condition: " + condition);
        }
        CfRuleState rule = mCfRules.get(ruleId);
        if (rule == null) {
            throw new IllegalStateException("CF rule not found for rule ID: " + ruleId);
        }
        rule.mEnabled = enabled;
        if (target != null) {
            rule.mTarget = target;
        }
        return this;
    }

    /**
     * Configures a specific Call Barring rule using Android CB type constants.
     *
     * @param cbType the Call Barring type constant from {@link ImsUtImplBase}
     * @param enabled {@code true} if the rule is enabled, {@code false} otherwise
     * @return this builder instance
     */
    public SscXmlBuilder setCallBarring(int cbType, boolean enabled) {
        String icbRuleId = mapIcbTypeToRuleId(cbType);
        if (icbRuleId != null) {
            CbRuleState rule = mIcbRules.get(icbRuleId);
            if (rule == null) {
                throw new IllegalStateException("ICB rule not found for rule ID: " + icbRuleId);
            }
            rule.mEnabled = enabled;
            return this;
        }
        String ocbRuleId = mapOcbTypeToRuleId(cbType);
        if (ocbRuleId != null) {
            CbRuleState rule = mOcbRules.get(ocbRuleId);
            if (rule == null) {
                throw new IllegalStateException("OCB rule not found for rule ID: " + ocbRuleId);
            }
            rule.mEnabled = enabled;
            return this;
        }
        throw new IllegalArgumentException("Unsupported or unmapped Call Barring type: " + cbType);
    }

    /**
     * Sets whether OIP is active in the configuration.
     *
     * @param active {@code true} to activate OIP, {@code false} otherwise
     * @return this builder instance
     */
    public SscXmlBuilder setOipActive(boolean active) {
        mOipActive = active;
        return this;
    }

    /**
     * Sets whether OIR is active in the configuration.
     *
     * @param active {@code true} to activate OIR, {@code false} otherwise
     * @return this builder instance
     */
    public SscXmlBuilder setOirActive(boolean active) {
        mOirActive = active;
        return this;
    }

    /**
     * Sets the default behaviour for OIR.
     *
     * @param behaviour the default presentation behaviour
     * @return this builder instance
     */
    public SscXmlBuilder setOirDefaultBehaviour(String behaviour) {
        mOirDefaultBehaviour = behaviour;
        return this;
    }

    /**
     * Sets whether TIP is active in the configuration.
     *
     * @param active {@code true} to activate TIP, {@code false} otherwise
     * @return this builder instance
     */
    public SscXmlBuilder setTipActive(boolean active) {
        mTipActive = active;
        return this;
    }

    /**
     * Sets whether TIR is active in the configuration.
     *
     * @param active {@code true} to activate TIR, {@code false} otherwise
     * @return this builder instance
     */
    public SscXmlBuilder setTirActive(boolean active) {
        mTirActive = active;
        return this;
    }

    /**
     * Sets the default behaviour for TIR.
     *
     * @param behaviour the default presentation behaviour
     * @return this builder instance
     */
    public SscXmlBuilder setTirDefaultBehaviour(String behaviour) {
        mTirDefaultBehaviour = behaviour;
        return this;
    }

    /**
     * Returns whether Call Waiting is active in the configuration.
     *
     * @return {@code true} if Call Waiting is active, {@code false} otherwise
     */
    public boolean isCwActive() {
        return mCwActive;
    }

    /**
     * Returns whether OIP is active in the configuration.
     *
     * @return {@code true} if OIP is active, {@code false} otherwise
     */
    public boolean isOipActive() {
        return mOipActive;
    }

    /**
     * Returns whether OIR is active in the configuration.
     *
     * @return {@code true} if OIR is active, {@code false} otherwise
     */
    public boolean isOirActive() {
        return mOirActive;
    }

    /**
     * Returns whether TIP is active in the configuration.
     *
     * @return {@code true} if TIP is active, {@code false} otherwise
     */
    public boolean isTipActive() {
        return mTipActive;
    }

    /**
     * Returns whether TIR is active in the configuration.
     *
     * @return {@code true} if TIR is active, {@code false} otherwise
     */
    public boolean isTirActive() {
        return mTirActive;
    }

    /**
     * Builds the entire XML document.
     *
     * @return the full simservs XML document string
     */
    public String build() {
        return ENTIRE_DOC_TEMPLATE
                .replace("{cw_section}", buildCwSection())
                .replace("{cf_section}", buildCfSection())
                .replace("{cf_serv_cap}", CF_SERV_CAP_TEMPLATE)
                .replace("{oip_section}", buildOipSection())
                .replace("{oir_section}", buildOirSection())
                .replace("{tip_section}", buildTipSection())
                .replace("{tir_section}", buildTirSection())
                .replace("{icb_section}", buildIcbSection())
                .replace("{ocb_section}", buildOcbSection());
    }


    /**
     * Builds the {@code <ss:communication-diversion>} XML element for Call Forwarding
     * query response.
     *
     * @param condition the Call Forwarding reason constant
     * @param enabled {@code true} if the rule is enabled, {@code false} otherwise
     * @param target the forwarding target URI/number
     * @return the {@code <ss:communication-diversion>} XML fragment string
     */
    public String buildCfXml(int condition, boolean enabled, String target) {
        String ruleId = mapConditionToRuleId(condition);
        if (ruleId == null) {
            throw new IllegalArgumentException(
                    "Unsupported or unmapped Call Forwarding condition: " + condition);
        }

        CfRuleState defaultRule = mCfRules.get(ruleId);
        if (defaultRule == null) {
            throw new IllegalStateException("CF rule not found for rule ID: " + ruleId);
        }

        // Create rule XML for fragment
        String ruleXml = CF_RULE_TEMPLATE
                .replace("{rule_id}", ruleId)
                .replace("{rule_deactivated}", !enabled ? "<ss:rule-deactivated/>" : "")
                .replace("{condition}", defaultRule.mCondition != null
                        ? "<ss:" + defaultRule.mCondition + "/>" : "")
                .replace("{media}",
                        "<ss:media>audio</ss:media>") // Tests expect audio media in fragment
                .replace("{target}", target != null
                        ? "<ss:target>" + target + "</ss:target>" : "")
                .replace("{extra_actions}", ""); // No extra actions in fragments

        String noReplyTimerTag = "";
        if (condition == CDIV_CF_REASON_NO_REPLY) {
            noReplyTimerTag = "<ss:NoReplyTimer>" + mNoReplyTimer + "</ss:NoReplyTimer>";
        }

        return CF_QUERY_RESP_TEMPLATE
                .replace("{no_reply_timer_tag}", noReplyTimerTag)
                .replace("{cf_rule}", ruleXml);
    }

    /**
     * Builds the {@code <ss:communication-diversion>} XML element for Call Forwarding
     * query response using the current configured state.
     *
     * @param condition the Call Forwarding reason constant
     * @return the {@code <ss:communication-diversion>} XML fragment string
     */
    public String buildCfXml(int condition) {
        String ruleId = mapConditionToRuleId(condition);
        if (ruleId == null) {
            throw new IllegalArgumentException(
                    "Unsupported or unmapped Call Forwarding condition: " + condition);
        }
        CfRuleState rule = mCfRules.get(ruleId);
        if (rule == null) {
            throw new IllegalStateException("CF rule not found for rule ID: " + ruleId);
        }
        return buildCfXml(condition, rule.mEnabled, rule.mTarget);
    }

    /**
     * Builds the {@code <ss:communication-waiting>} XML fragment.
     *
     * @param active {@code true} if Call Waiting is active, {@code false} otherwise
     * @return the {@code <ss:communication-waiting>} XML fragment string
     */
    public String buildCwXml(boolean active) {
        return CW_TEMPLATE
                .replace("{cw_active}", String.valueOf(active))
                .replace("{xmlns_decls}", XMLNS_SS);
    }

    /**
     * Builds the {@code <ss:communication-waiting>} XML fragment using the current configured
     * state.
     *
     * @return the {@code <ss:communication-waiting>} XML fragment string
     */
    public String buildCwXml() {
        return buildCwXml(mCwActive);
    }

    /**
     * Builds the {@code <ss:originating-identity-presentation>} XML fragment.
     *
     * @param active {@code true} if OIP is active, {@code false} otherwise
     * @return the {@code <ss:originating-identity-presentation>} XML fragment string
     */
    public String buildOipXml(boolean active) {
        return OIP_TEMPLATE
                .replace("{oip_active}", String.valueOf(active))
                .replace("{xmlns_decls}", XMLNS_SS);
    }

    /**
     * Builds the {@code <ss:originating-identity-presentation>} XML fragment using the current
     * configured state.
     *
     * @return the {@code <ss:originating-identity-presentation>} XML fragment string
     */
    public String buildOipXml() {
        return buildOipXml(mOipActive);
    }

    /**
     * Builds the {@code <ss:originating-identity-presentation-restriction>} XML fragment.
     *
     * @param active {@code true} if OIR is active, {@code false} otherwise
     * @param defaultBehaviour the default presentation behaviour
     * @return the {@code <ss:originating-identity-presentation-restriction>} XML fragment string
     */
    public String buildOirXml(boolean active, String defaultBehaviour) {
        return OIR_TEMPLATE
                .replace("{oir_active}", String.valueOf(active))
                .replace("{oir_default_behaviour}", defaultBehaviour)
                .replace("{xmlns_decls}", XMLNS_SS);
    }

    /**
     * Builds the {@code <ss:originating-identity-presentation-restriction>} XML fragment using
     * the current configured state.
     *
     * @return the {@code <ss:originating-identity-presentation-restriction>} XML fragment string
     */
    public String buildOirXml() {
        return buildOirXml(mOirActive, mOirDefaultBehaviour);
    }

    /**
     * Builds the {@code <ss:terminating-identity-presentation>} XML fragment.
     *
     * @param active {@code true} if TIP is active, {@code false} otherwise
     * @return the {@code <ss:terminating-identity-presentation>} XML fragment string
     */
    public String buildTipXml(boolean active) {
        return TIP_TEMPLATE
                .replace("{tip_active}", String.valueOf(active))
                .replace("{xmlns_decls}", XMLNS_SS);
    }

    /**
     * Builds the {@code <ss:terminating-identity-presentation>} XML fragment using the current
     * configured state.
     *
     * @return the {@code <ss:terminating-identity-presentation>} XML fragment string
     */
    public String buildTipXml() {
        return buildTipXml(mTipActive);
    }

    /**
     * Builds the {@code <ss:terminating-identity-presentation-restriction>} XML fragment.
     *
     * @param active {@code true} if TIR is active, {@code false} otherwise
     * @param defaultBehaviour the default presentation behaviour
     * @return the {@code <ss:terminating-identity-presentation-restriction>} XML fragment string
     */
    public String buildTirXml(boolean active, String defaultBehaviour) {
        return TIR_TEMPLATE
                .replace("{tir_active}", String.valueOf(active))
                .replace("{tir_default_behaviour}", defaultBehaviour)
                .replace("{xmlns_decls}", XMLNS_SS);
    }

    /**
     * Builds the {@code <ss:terminating-identity-presentation-restriction>} XML fragment using
     * the current configured state.
     *
     * @return the {@code <ss:terminating-identity-presentation-restriction>} XML fragment string
     */
    public String buildTirXml() {
        return buildTirXml(mTirActive, mTirDefaultBehaviour);
    }

    /**
     * Builds the {@code <ss:incoming-communication-barring>} XML fragment for query response.
     *
     * @param cbType the Call Barring type constant
     * @param enabled {@code true} if the rule is enabled, {@code false} otherwise
     * @return the {@code <ss:incoming-communication-barring>} XML fragment string
     */
    public String buildIcbXml(int cbType, boolean enabled) {
        String ruleId = mapIcbTypeToRuleId(cbType);
        if (ruleId == null) {
            throw new IllegalArgumentException(
                    "Unsupported or unmapped ICB type: " + cbType);
        }
        CbRuleState rule = mIcbRules.get(ruleId);
        if (rule == null) {
            throw new IllegalStateException("ICB rule not found for rule ID: " + ruleId);
        }
        String conditionTag = rule.mCondition != null ? "<ss:" + rule.mCondition + "/>" : "";
        String mediaTag = rule.mMedia != null ? "<ss:media>" + rule.mMedia + "</ss:media>" : "";

        String ruleXml = ICB_RULE_TEMPLATE
                .replace("{rule_id}", ruleId)
                .replace("{rule_deactivated}", !enabled ? "<ss:rule-deactivated/>" : "")
                .replace("{condition}", conditionTag)
                .replace("{media}", mediaTag);

        return ICB_QUERY_RESP_TEMPLATE
                .replace("{icb_rule}", ruleXml);
    }

    /**
     * Builds the {@code <ss:outgoing-communication-barring>} XML fragment for query response.
     *
     * @param cbType the Call Barring type constant
     * @param enabled {@code true} if the rule is enabled, {@code false} otherwise
     * @return the {@code <ss:outgoing-communication-barring>} XML fragment string
     */
    public String buildOcbXml(int cbType, boolean enabled) {
        String ruleId = mapOcbTypeToRuleId(cbType);
        if (ruleId == null) {
            throw new IllegalArgumentException(
                    "Unsupported or unmapped OCB type: " + cbType);
        }
        CbRuleState rule = mOcbRules.get(ruleId);
        if (rule == null) {
            throw new IllegalStateException("OCB rule not found for rule ID: " + ruleId);
        }
        String conditionTag = rule.mCondition != null ? "<ss:" + rule.mCondition + "/>" : "";
        String mediaTag = rule.mMedia != null ? "<ss:media>" + rule.mMedia + "</ss:media>" : "";

        String ruleXml = OCB_RULE_TEMPLATE
                .replace("{rule_id}", ruleId)
                .replace("{rule_deactivated}", !enabled ? "<ss:rule-deactivated/>" : "")
                .replace("{condition}", conditionTag)
                .replace("{media}", mediaTag);

        return OCB_QUERY_RESP_TEMPLATE
                .replace("{ocb_rule}", ruleXml);
    }

    /**
     * Builds Call Barring ({@code <ss:incoming-communication-barring>} or
     * {@code <ss:outgoing-communication-barring>}) XML fragment for query response.
     *
     * @param cbType the Call Barring type constant
     * @param enabled {@code true} if the rule is enabled, {@code false} otherwise
     * @return the Call Barring XML fragment string
     */
    public String buildCbXml(int cbType, boolean enabled) {
        if (mapIcbTypeToRuleId(cbType) != null) {
            return buildIcbXml(cbType, enabled);
        } else if (mapOcbTypeToRuleId(cbType) != null) {
            return buildOcbXml(cbType, enabled);
        }
        throw new IllegalArgumentException(
                "Unsupported or unmapped Call Barring type: " + cbType);
    }

    /**
     * Builds Call Barring ({@code <ss:incoming-communication-barring>} or
     * {@code <ss:outgoing-communication-barring>}) XML fragment for query response using the
     * current configured state.
     *
     * @param cbType the Call Barring type constant
     * @return the Call Barring XML fragment string
     */
    public String buildCbXml(int cbType) {
        String icbRuleId = mapIcbTypeToRuleId(cbType);
        if (icbRuleId != null) {
            CbRuleState rule = mIcbRules.get(icbRuleId);
            if (rule == null) {
                throw new IllegalStateException("ICB rule not found for rule ID: " + icbRuleId);
            }
            return buildIcbXml(cbType, rule.mEnabled);
        }
        String ocbRuleId = mapOcbTypeToRuleId(cbType);
        if (ocbRuleId != null) {
            CbRuleState rule = mOcbRules.get(ocbRuleId);
            if (rule == null) {
                throw new IllegalStateException("OCB rule not found for rule ID: " + ocbRuleId);
            }
            return buildOcbXml(cbType, rule.mEnabled);
        }
        throw new IllegalArgumentException(
                "Unsupported or unmapped Call Barring type: " + cbType);
    }

    private String buildCwSection() {
        return CW_TEMPLATE
                .replace("{cw_active}", String.valueOf(mCwActive))
                .replace("{xmlns_decls}", "");
    }

    private String buildCfSection() {
        StringBuilder rulesBuilder = new StringBuilder();
        for (CfRuleState rule : mCfRules.values()) {
            String ruleXml = CF_RULE_TEMPLATE
                    .replace("{rule_id}", rule.mId)
                    .replace("{rule_deactivated}",
                            !rule.mEnabled ? "<ss:rule-deactivated/>" : "")
                    .replace("{condition}",
                            rule.mCondition != null ? "<ss:" + rule.mCondition + "/>" : "")
                    .replace("{media}",
                            rule.mMedia != null ? "<ss:media>" + rule.mMedia + "</ss:media>" : "")
                    .replace("{target}", rule.mTarget != null
                            ? "<ss:target>" + rule.mTarget + "</ss:target>" : "")
                    .replace("{extra_actions}",
                            rule.mExtraActions != null ? rule.mExtraActions : "");
            rulesBuilder.append(ruleXml);
        }

        return CF_SECTION_TEMPLATE
                .replace("{cf_active}", String.valueOf(mCfActive))
                .replace("{no_reply_timer}", String.valueOf(mNoReplyTimer))
                .replace("{cf_rules}", rulesBuilder.toString());
    }

    private String buildOipSection() {
        return OIP_TEMPLATE
                .replace("{oip_active}", String.valueOf(mOipActive))
                .replace("{xmlns_decls}", "");
    }

    private String buildOirSection() {
        return OIR_TEMPLATE
                .replace("{oir_active}", String.valueOf(mOirActive))
                .replace("{oir_default_behaviour}", mOirDefaultBehaviour)
                .replace("{xmlns_decls}", "");
    }

    private String buildTipSection() {
        return TIP_TEMPLATE
                .replace("{tip_active}", String.valueOf(mTipActive))
                .replace("{xmlns_decls}", "");
    }

    private String buildTirSection() {
        return TIR_TEMPLATE
                .replace("{tir_active}", String.valueOf(mTirActive))
                .replace("{tir_default_behaviour}", mTirDefaultBehaviour)
                .replace("{xmlns_decls}", "");
    }

    private String buildIcbSection() {
        StringBuilder rulesBuilder = new StringBuilder();
        for (CbRuleState rule : mIcbRules.values()) {
            String ruleXml = ICB_RULE_TEMPLATE
                    .replace("{rule_id}", rule.mId)
                    .replace("{rule_deactivated}", !rule.mEnabled ? "<ss:rule-deactivated/>" : "")
                    .replace("{condition}",
                            rule.mCondition != null ? "<ss:" + rule.mCondition + "/>" : "")
                    .replace("{media}",
                            rule.mMedia != null ? "<ss:media>" + rule.mMedia + "</ss:media>" : "");
            rulesBuilder.append(ruleXml);
        }
        return ICB_SECTION_TEMPLATE
                .replace("{icb_active}", String.valueOf(mIcbActive))
                .replace("{icb_rules}", rulesBuilder.toString());
    }

    private String buildOcbSection() {
        StringBuilder rulesBuilder = new StringBuilder();
        for (CbRuleState rule : mOcbRules.values()) {
            String ruleXml = OCB_RULE_TEMPLATE
                    .replace("{rule_id}", rule.mId)
                    .replace("{rule_deactivated}", !rule.mEnabled ? "<ss:rule-deactivated/>" : "")
                    .replace("{condition}",
                            rule.mCondition != null ? "<ss:" + rule.mCondition + "/>" : "")
                    .replace("{media}",
                            rule.mMedia != null ? "<ss:media>" + rule.mMedia + "</ss:media>" : "");
            rulesBuilder.append(ruleXml);
        }
        return OCB_SECTION_TEMPLATE
                .replace("{ocb_active}", String.valueOf(mOcbActive))
                .replace("{ocb_rules}", rulesBuilder.toString());
    }

    private String mapConditionToRuleId(int condition) {
        return switch (condition) {
            case CDIV_CF_REASON_UNCONDITIONAL -> "call-diversion-unconditional-audio";
            case CDIV_CF_REASON_BUSY -> "call-diversion-busy";
            case CDIV_CF_REASON_NO_REPLY -> "call-diversion-no-reply";
            case CDIV_CF_REASON_NOT_REACHABLE -> "call-diversion-not-reachable";
            default -> null;
        };
    }

    private String mapIcbTypeToRuleId(int cbType) {
        return switch (cbType) {
            case ImsUtImplBase.CALL_BARRING_ALL_INCOMING -> SscXmlFormat.RULE_ID_BAIC;
            case ImsUtImplBase.CALL_BLOCKING_INCOMING_WHEN_ROAMING ->
                    SscXmlFormat.RULE_ID_BIC_WR;
            case ImsUtImplBase.CALL_BARRING_ANONYMOUS_INCOMING -> SscXmlFormat.RULE_ID_ACR;
            default -> null;
        };
    }

    private String mapOcbTypeToRuleId(int cbType) {
        return switch (cbType) {
            case ImsUtImplBase.CALL_BARRING_ALL_OUTGOING -> RULE_ID_BAOC_AUDIO;
            case ImsUtImplBase.CALL_BARRING_OUTGOING_INTL -> SscXmlFormat.RULE_ID_BOIC;
            case ImsUtImplBase.CALL_BARRING_OUTGOING_INTL_EXCL_HOME ->
                    SscXmlFormat.RULE_ID_BOIC_EXHC;
            default -> null;
        };
    }
}
